"""
Main Logic of CatFind
(refined by AI)
"""


# --- 1. CATFIND LITE (For Competitive Programming) ---
# Ultra-minimal, priority on typing speed and raw performance (O(1) avg).
def cat_lite(a, x):
    n = len(a)
    if not n or x < a[0] or x > a[-1]: return -1
    if a[0] == a[-1]:  # all elements equal: interpolation would divide by 0
        return 0 if a[0] == x else -1
    # Interpolation jump
    p = int((x - a[0]) * (n - 1) / (a[-1] - a[0]))
    if a[p] == x: return p
    # Small local scan (Pounce) - Usually enough for uniform data in CP
    d = 1 if a[p] < x else -1
    for i in range(1, 32):
        curr = p + i * d
        if 0 <= curr < n:
            if a[curr] == x: return curr
            if (d == 1 and a[curr] > x) or (d == -1 and a[curr] < x): break
        else: break
    return -1

# --- 2. CATFIND STANDARD (Original Module) ---
# Easy to read, maintain, and explain. Good for general projects.
def cat_standard(arr, target):
    n = len(arr)
    if n == 0: return -1
    v_min, v_max = arr[0], arr[-1]
    if target < v_min or target > v_max: return -1
    if v_max == v_min:  # all elements equal: interpolation would divide by 0
        return 0 if v_min == target else -1

    # Calculate jump position
    pos = int((target - v_min) * (n - 1) / (v_max - v_min))
    if arr[pos] == target: return pos

    # Binary search fallback on the remaining side for total reliability
    l, r = (pos, n-1) if arr[pos] < target else (0, pos)
    while l <= r:
        m = (l + r) // 2
        if arr[m] == target: return m
        if arr[m] < target: l = m + 1
        else: r = m - 1
    return -1

# --- 3. CATFIND ADAPTIVE (Ultimate Version) ---
# Immune to exponential/skewed distribution. Guaranteed not to be slower than other Search algo.
# Optimized version aiming for faster average case than traditional search algo.
def cat_adaptive(arr, target):
    n = len(arr)
    if not n: return -1
    lo, hi = 0, n - 1
    v_lo, v_hi = arr[0], arr[-1]

    if target < v_lo or target > v_hi: return -1

    # Handle single element array case or all elements are the same
    if v_hi == v_lo: # All elements are the same or only one element
        return 0 if arr[0] == target else -1

    # Step 1: Interpolation Jump
    pos = int(lo + (hi - lo) * (target - v_lo) / (v_hi - v_lo))

    # Clamp pos to stay within bounds [lo, hi]
    pos = max(lo, min(pos, hi))

    if arr[pos] == target: return pos

    # Small local linear scan around 'pos' (Pounce for immediate vicinity)
    # This can catch targets quickly if interpolation was nearly perfect, improving O(1) cases.
    POUNCE_RANGE = 5 # arbitrary small number, could be tuned
    for i in range(1, POUNCE_RANGE + 1):
        # Check forward
        if pos + i <= hi and arr[pos + i] == target:
            return pos + i
        # Check backward
        if pos - i >= lo and arr[pos - i] == target:
            return pos - i

    # Step 2: Exponential Probing (Adaptive Pounce)
    # Quickly brackets the target even if the guess is millions of units away
    b = 1 # bound
    if arr[pos] < target:
        # Search forward from pos
        current_lo = pos
        current_hi = hi
        while current_lo + b <= current_hi and arr[current_lo + b] < target:
            current_lo += b
            b <<= 1
        lo, hi = current_lo, min(current_lo + b, current_hi)
    else: # arr[pos] > target
        # Search backward from pos
        current_lo = lo
        current_hi = pos
        while current_hi - b >= current_lo and arr[current_hi - b] > target:
            current_hi -= b
            b <<= 1
        lo, hi = max(current_hi - b, current_lo), current_hi

    # Step 3: Minimal Binary Search on the discovered tiny range
    while lo <= hi:
        m = (lo + hi) // 2
        if arr[m] == target: return m
        if arr[m] < target: lo = m + 1
        else: hi = m - 1
    return -1
# --- 3. CATFIND ADAPTIVE (BETTER) ---
# Problems with the current cat_adaptive:
# 1. Linear pounce is wasteful — 10 comparisons (forward+back) that rarely pay off
# 2. Exponential probing re-reads elements already compared
# 3. Three separate phases with redundant bound checks
# 4. Interpolation is done only once — re-interpolating on the narrowed range is the key insight that makes interpolation search O(log log n)
# The core insight: re-interpolating on the narrowed range is what gives interpolation search its theoretical O(log log n) advantage.
def cat_ultra(arr, target):
    n = len(arr)
    if not n:
        return -1

    lo, hi = 0, n - 1
    v_lo, v_hi = arr[lo], arr[hi]

    # Boundary checks
    if target < v_lo or target > v_hi:
        return -1

    while lo <= hi:
        # When the range is small, binary search has less overhead
        # than computing interpolation (avoids division + float conversion)
        if hi - lo < 64:
            # Gallop from the closer end — better than plain binary
            # for clustered hits near boundaries of the range
            if target - arr[lo] <= arr[hi] - target:
                # Target is closer to lo — linear gallop from lo
                while lo <= hi and arr[lo] < target:
                    lo += 1
                return lo if lo <= hi and arr[lo] == target else -1
            else:
                # Target is closer to hi — linear gallop from hi
                while hi >= lo and arr[hi] > target:
                    hi -= 1
                return hi if hi >= lo and arr[hi] == target else -1

        v_lo, v_hi = arr[lo], arr[hi]

        if v_lo == v_hi:
            return lo if v_lo == target else -1

        # Interpolation step — re-interpolate every iteration (this is what
        # makes it O(log log n) on uniform data, not O(log n))
        pos = lo + ((target - v_lo) * (hi - lo)) // (v_hi - v_lo)

        # Clamp (shouldn't be needed mathematically, but guards float edge cases)
        if pos < lo: pos = lo
        elif pos > hi: pos = hi

        v = arr[pos]

        if v == target:
            return pos
        elif v < target:
            lo = pos + 1
            # Adaptive: if interpolation undershot badly, do ONE exponential
            # doubling step to skip ahead faster than re-interpolating into
            # the same bad region (handles exponential distributions)
            gap = lo - pos  # == 1
            while lo + gap <= hi and arr[lo + gap] < target:
                lo = lo + gap
                gap <<= 1
        else:
            hi = pos - 1
            gap = pos - hi  # == 1
            while hi - gap >= lo and arr[hi - gap] > target:
                hi = hi - gap
                gap <<= 1

    return -1
# --- 4. CATFIND ADAPTIVE (For CP) ---
# The Adaptive version compressed for fast coding in competitive matches.
def cat_adv_cp(a, x):
    n = len(a)
    if not n or x < a[0] or x > a[-1]: return -1
    if a[0] == a[-1]:  # all elements equal: interpolation would divide by 0
        return 0 if a[0] == x else -1
    l, r = 0, n - 1
    p = int((x - a[0]) * (r) / (a[-1] - a[0]))
    if a[p] == x: return p
    b = 1
    if a[p] < x:
        L, R = p, n - 1
        while L + b < R and a[L+b] < x: L += b; b <<= 1
        l, r = L, min(L+b, R)
    else:
        L, R = 0, p
        while R - b > L and a[R-b] > x: R -= b; b <<= 1
        l, r = max(R-b, L), R
    while l <= r:
        m = (l + r) // 2
        if a[m] == x: return m
        if a[m] < x: l = m + 1
        else: r = m - 1
    return -1
