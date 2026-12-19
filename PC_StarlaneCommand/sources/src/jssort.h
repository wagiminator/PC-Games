// STARLANE COMMAND (native): Array.prototype.sort exactly as Chrome's V8 does it since Chromium 149 (June 2026):
// arrays of fewer than 16 elements by binary insertion, longer ones by TimSort (runs, binary insertion up to the minimum
// run length, galloping merges) with the Powersort merge policy. Checked against Chrome's comparator call sequence.
// The campaign generator sorts with comparators that draw random numbers, so the result – and every later random
// number – depends on which comparisons the sort makes in which order; std::sort would give other maps.
#pragma once
#include <algorithm>
#include <functional>
#include <vector>

namespace AG {  // (from the Aviation General port)
template <class T>
void jsSort(std::vector<T>& a, const std::function<double(const T&, const T&)>& cmp) {
  const int n = (int)a.size();
  if (n < 2) return;
  const int MIN_GALLOP = 7;
  int minGallop = MIN_GALLOP;
  std::vector<int> runBase, runLen;
  std::vector<T> tmp;
  auto C = [&](const T& x, const T& y) { return cmp(x, y); };

  auto countAndMakeRun = [&](int lowArg, int high) {
    int low = lowArg + 1;
    if (low == high) return 1;
    int runLength = 2;
    T elementLow = a[low], elementLowPre = a[low - 1];
    double order = C(elementLow, elementLowPre);
    bool desc = order < 0;
    T previous = elementLow;
    for (int i = low + 1; i < high; ++i) {
      T cur = a[i];
      order = C(cur, previous);
      if (desc) { if (order >= 0) break; } else { if (order < 0) break; }
      previous = cur; ++runLength;
    }
    if (desc) std::reverse(a.begin() + lowArg, a.begin() + lowArg + runLength);
    return runLength;
  };
  auto binaryInsertionSort = [&](int low, int startArg, int high) {
    int start = low == startArg ? startArg + 1 : startArg;
    for (; start < high; ++start) {
      int left = low, right = start;
      T pivot = a[start];
      while (left < right) {
        int mid = left + ((right - left) >> 1);
        if (C(pivot, a[mid]) < 0) right = mid; else left = mid + 1;
      }
      for (int p = start; p > left; --p) a[p] = a[p - 1];
      a[left] = pivot;
    }
  };
  // arr: the array the run lives in (a or tmp)
  auto gallopLeft = [&](std::vector<T>& arr, const T& key, int base, int length, int hint) {
    int lastOfs = 0, offset = 1;
    double order = C(arr[base + hint], key);
    if (order < 0) {
      int maxOfs = length - hint;
      while (offset < maxOfs) {
        if (C(arr[base + hint + offset], key) >= 0) break;
        lastOfs = offset; offset = (offset << 1) + 1;
        if (offset <= 0) offset = maxOfs;
      }
      if (offset > maxOfs) offset = maxOfs;
      lastOfs += hint; offset += hint;
    } else {
      int maxOfs = hint + 1;
      while (offset < maxOfs) {
        if (C(arr[base + hint - offset], key) < 0) break;
        lastOfs = offset; offset = (offset << 1) + 1;
        if (offset <= 0) offset = maxOfs;
      }
      if (offset > maxOfs) offset = maxOfs;
      int t = lastOfs; lastOfs = hint - offset; offset = hint - t;
    }
    lastOfs++;
    while (lastOfs < offset) {
      int m = lastOfs + ((offset - lastOfs) >> 1);
      if (C(arr[base + m], key) < 0) lastOfs = m + 1; else offset = m;
    }
    return offset;
  };
  auto gallopRight = [&](std::vector<T>& arr, const T& key, int base, int length, int hint) {
    int lastOfs = 0, offset = 1;
    double order = C(key, arr[base + hint]);
    if (order < 0) {
      int maxOfs = hint + 1;
      while (offset < maxOfs) {
        if (C(key, arr[base + hint - offset]) >= 0) break;
        lastOfs = offset; offset = (offset << 1) + 1;
        if (offset <= 0) offset = maxOfs;
      }
      if (offset > maxOfs) offset = maxOfs;
      int t = lastOfs; lastOfs = hint - offset; offset = hint - t;
    } else {
      int maxOfs = length - hint;
      while (offset < maxOfs) {
        if (C(key, arr[base + hint + offset]) < 0) break;
        lastOfs = offset; offset = (offset << 1) + 1;
        if (offset <= 0) offset = maxOfs;
      }
      if (offset > maxOfs) offset = maxOfs;
      lastOfs += hint; offset += hint;
    }
    lastOfs++;
    while (lastOfs < offset) {
      int m = lastOfs + ((offset - lastOfs) >> 1);
      if (C(key, arr[base + m]) < 0) offset = m; else lastOfs = m + 1;
    }
    return offset;
  };
  auto copy = [](std::vector<T>& src, int s, std::vector<T>& dst, int d, int len) {
    if (&src == &dst && s < d) { for (int i = len - 1; i >= 0; i--) dst[d + i] = src[s + i]; }
    else for (int i = 0; i < len; i++) dst[d + i] = src[s + i];
  };
  auto mergeLow = [&](int baseA, int lengthA, int baseB, int lengthB) {
    tmp.assign(a.begin() + baseA, a.begin() + baseA + lengthA);
    int dest = baseA, cursorTemp = 0, cursorB = baseB;
    a[dest++] = a[cursorB++];
    enum { RUN, SUCCEED, COPYB } end = RUN;
    if (--lengthB == 0) end = SUCCEED;
    else if (lengthA == 1) end = COPYB;
    while (end == RUN) {
      int winsA = 0, winsB = 0;
      for (;;) {
        if (C(a[cursorB], tmp[cursorTemp]) < 0) {
          a[dest++] = a[cursorB++]; ++winsB; --lengthB; winsA = 0;
          if (lengthB == 0) { end = SUCCEED; break; }
          if (winsB >= minGallop) break;
        } else {
          a[dest++] = tmp[cursorTemp++]; ++winsA; --lengthA; winsB = 0;
          if (lengthA == 1) { end = COPYB; break; }
          if (winsA >= minGallop) break;
        }
      }
      if (end != RUN) break;
      ++minGallop;
      bool first = true;
      while (winsA >= MIN_GALLOP || winsB >= MIN_GALLOP || first) {
        first = false;
        minGallop = std::max(1, minGallop - 1);
        winsA = gallopRight(tmp, a[cursorB], cursorTemp, lengthA, 0);
        if (winsA > 0) {
          copy(tmp, cursorTemp, a, dest, winsA);
          dest += winsA; cursorTemp += winsA; lengthA -= winsA;
          if (lengthA == 1) { end = COPYB; break; }
          if (lengthA == 0) { end = SUCCEED; break; }
        }
        a[dest++] = a[cursorB++];
        if (--lengthB == 0) { end = SUCCEED; break; }
        winsB = gallopLeft(a, tmp[cursorTemp], cursorB, lengthB, 0);
        if (winsB > 0) {
          copy(a, cursorB, a, dest, winsB);
          dest += winsB; cursorB += winsB; lengthB -= winsB;
          if (lengthB == 0) { end = SUCCEED; break; }
        }
        a[dest++] = tmp[cursorTemp++];
        if (--lengthA == 1) { end = COPYB; break; }
      }
      if (end != RUN) break;
      ++minGallop;
    }
    if (end == SUCCEED) { if (lengthA > 0) copy(tmp, cursorTemp, a, dest, lengthA); }
    else { copy(a, cursorB, a, dest, lengthB); a[dest + lengthB] = tmp[cursorTemp]; }
  };
  auto mergeHigh = [&](int baseA, int lengthA, int baseB, int lengthB) {
    tmp.assign(a.begin() + baseB, a.begin() + baseB + lengthB);
    int dest = baseB + lengthB - 1, cursorTemp = lengthB - 1, cursorA = baseA + lengthA - 1;
    a[dest--] = a[cursorA--];
    enum { RUN, SUCCEED, COPYA } end = RUN;
    if (--lengthA == 0) end = SUCCEED;
    else if (lengthB == 1) end = COPYA;
    while (end == RUN) {
      int winsA = 0, winsB = 0;
      for (;;) {
        if (C(tmp[cursorTemp], a[cursorA]) < 0) {
          a[dest--] = a[cursorA--]; ++winsA; --lengthA; winsB = 0;
          if (lengthA == 0) { end = SUCCEED; break; }
          if (winsA >= minGallop) break;
        } else {
          a[dest--] = tmp[cursorTemp--]; ++winsB; --lengthB; winsA = 0;
          if (lengthB == 1) { end = COPYA; break; }
          if (winsB >= minGallop) break;
        }
      }
      if (end != RUN) break;
      ++minGallop;
      bool first = true;
      while (winsA >= MIN_GALLOP || winsB >= MIN_GALLOP || first) {
        first = false;
        minGallop = std::max(1, minGallop - 1);
        int k = gallopRight(a, tmp[cursorTemp], baseA, lengthA, lengthA - 1);
        winsA = lengthA - k;
        if (winsA > 0) {
          dest -= winsA; cursorA -= winsA;
          copy(a, cursorA + 1, a, dest + 1, winsA);
          lengthA -= winsA;
          if (lengthA == 0) { end = SUCCEED; break; }
        }
        a[dest--] = tmp[cursorTemp--];
        if (--lengthB == 1) { end = COPYA; break; }
        k = gallopLeft(tmp, a[cursorA], 0, lengthB, lengthB - 1);
        winsB = lengthB - k;
        if (winsB > 0) {
          dest -= winsB; cursorTemp -= winsB;
          copy(tmp, cursorTemp + 1, a, dest + 1, winsB);
          lengthB -= winsB;
          if (lengthB == 1) { end = COPYA; break; }
          if (lengthB == 0) { end = SUCCEED; break; }
        }
        a[dest--] = a[cursorA--];
        if (--lengthA == 0) { end = SUCCEED; break; }
      }
      if (end != RUN) break;
      ++minGallop;
    }
    if (end == SUCCEED) { if (lengthB > 0) copy(tmp, 0, a, dest - (lengthB - 1), lengthB); }
    else { dest -= lengthA; cursorA -= lengthA; copy(a, cursorA + 1, a, dest + 1, lengthA); a[dest] = tmp[cursorTemp]; }
  };
  auto mergeAt = [&](int i) {
    int baseA = runBase[i], lengthA = runLen[i], baseB = runBase[i + 1], lengthB = runLen[i + 1];
    runLen[i] = lengthA + lengthB;
    runBase.erase(runBase.begin() + i + 1); runLen.erase(runLen.begin() + i + 1);
    int k = gallopRight(a, a[baseB], baseA, lengthA, 0);
    baseA += k; lengthA -= k;
    if (lengthA == 0) return;
    lengthB = gallopLeft(a, a[baseA + lengthA - 1], baseB, lengthB, lengthB - 1);
    if (lengthB == 0) return;
    if (lengthA <= lengthB) mergeLow(baseA, lengthA, baseB, lengthB); else mergeHigh(baseA, lengthA, baseB, lengthB);
  };
  auto mergeForceCollapse = [&] {
    while (runLen.size() > 1) {
      int m = (int)runLen.size() - 2;
      if (m > 0 && runLen[m - 1] < runLen[m + 1]) --m;
      mergeAt(m);
    }
  };
  if (n < 16) { binaryInsertionSort(0, 1, n); return; }
  // minimum run lengths as CPython 3.14 computes them: n split into 2^e runs as equal as possible
  long mrE = 0, mrMask, mrCur = 0;
  { long x = n; while (x >= 64) { x >>= 1; ++mrE; } mrMask = (1L << mrE) - 1; }
  auto minrunNext = [&] { mrCur += n; long r = mrCur >> mrE; mrCur &= mrMask; return (int)r; };
  std::vector<int> runPower;
  // Powersort: the power of the boundary between the last run and the new one (as CPython's powerloop)
  auto power = [&](long s1, long n1, long n2) {
    int result = 0;
    long a = 2 * s1 + n1, b = a + n1 + n2;
    for (;;) {
      ++result;
      if (a >= n) { a -= n; b -= n; }
      else if (b >= n) break;
      a <<= 1; b <<= 1;
    }
    return result;
  };
  int remaining = n, low = 0;
  while (remaining != 0) {
    int cur = countAndMakeRun(low, low + remaining);
    int minRun = minrunNext();
    if (cur < minRun) { int forced = std::min(minRun, remaining); binaryInsertionSort(low, low + cur, low + forced); cur = forced; }
    if (!runLen.empty()) {
      int pw = power(runBase.back(), runLen.back(), cur);
      while (runLen.size() > 1 && runPower[runPower.size() - 2] > pw) { mergeAt((int)runLen.size() - 2); runPower.pop_back(); }
      runPower.back() = pw;
    }
    runBase.push_back(low); runLen.push_back(cur); runPower.push_back(0);
    low += cur; remaining -= cur;
  }
  mergeForceCollapse();
}
}  // namespace AG
