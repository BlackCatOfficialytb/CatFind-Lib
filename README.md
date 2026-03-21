# CatFind
> yea i totally just make a new find modules that faster than Bin search i swear i made it
## How it works

Basically, it combine the Interpolation Search + Hash With Exponential Probing, that fixes the O(n) worst cases when Exponential cases happen (the Adaptive one)

## How I made these

On a beautiful day in March 2026—specifically the 20th—after the midterm exams, I trying to making things so I started from Interpolation Search
```py
#not a real code from me
def isr(inputlist, lw, hi, x):
    
    if (lw <= hi and x >= inputlist[lw] and x <= inputlist[hi]):

        #find the mid
        pos = lw + ((hi - lw) // (inputlist[hi] - inputlist[lw]) *
                    (x - inputlist[lw]))

        # Condition of target found
        if inputlist[pos] == x:
            return pos

        # If x is larger, x is in right subarray
        if inputlist[pos] < x:
            return isr(inputlist, pos + 1, hi, x)

        # If x is smaller, x is in left subarray
        if inputlist[pos] > x:
            return isr(inputlist, lo, pos - 1, x)
    return -1
```
I hardly notice if the list is exponent of anything like 10, it cooked

So i googling and found hash search is faster but it slower when preparing

And i'm think if we combined together, how fast it is?

Yea so i jumped to gemini and cooking until i made these (I'm not vibe coded these I just using it as a tool to make the better code and benchmarking it)

## Benchmarking 
<img width="2190" height="732" alt="bench1" src="https://github.com/user-attachments/assets/5cc27283-22bc-4173-a8c2-323e66c68413" />
<img width="2190" height="732" alt="bench2" src="https://github.com/user-attachments/assets/599e5c52-cac2-44e0-9dbc-c38a47c51fb8" />

## License

You are f**king allowed to use full of them

## Contact

Discord: dsc.gg/blackcatofficial Or dsc.gg/quackcommunity

Email: quanvm0501alt1@tutamail.com
