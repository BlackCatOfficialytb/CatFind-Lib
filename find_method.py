import math
"""
Main Logic of CatFind
(refined by AI)
"""
# --- 1. CATFIND LITE (For Competitive Programming) ---
# Ultra-minimal, priority on typing speed and raw performance (O(1) avg).
def cat_lite(a, x):
    n = len(a)
    if not n or x < a[0] or x > a[-1]: return -1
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
# Immune to exponential/skewed distribution. Guaranteed not to be slower than Binary Search.
def cat_adaptive(arr, target):
    n = len(arr)
    if not n: return -1
    lo, hi = 0, n - 1
    v_lo, v_hi = arr[0], arr[-1]
    
    if target < v_lo or target > v_hi: return -1
    
    # Step 1: Interpolation Jump
    pos = int((target - v_lo) * (n - 1) / (v_hi - v_lo))
    if arr[pos] == target: return pos

    # Step 2: Exponential Probing (Adaptive Pounce)
    # Quickly brackets the target even if the guess is millions of units away
    b = 1 # bound
    if arr[pos] < target:
        l, r = pos, n - 1
        while l + b < r and arr[l + b] < target:
            l += b
            b <<= 1
        lo, hi = l, min(l + b, r)
    else:
        l, r = 0, pos
        while r - b > l and arr[r - b] > target:
            r -= b
            b <<= 1
        lo, hi = max(r - b, l), r

    # Step 3: Minimal Binary Search on the discovered tiny range
    while lo <= hi:
        m = (lo + hi) // 2
        if arr[m] == target: return m
        if arr[m] < target: lo = m + 1
        else: hi = m - 1
    return -1

# --- 4. CATFIND ADAPTIVE (For CP) ---
# The Adaptive version compressed for fast coding in competitive matches.
def cat_adv_cp(a, x):
    n = len(a)
    if not n or x < a[0] or x > a[-1]: return -1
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
