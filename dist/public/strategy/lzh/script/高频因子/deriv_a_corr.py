import numpy as np
from scipy.stats import spearmanr

def deriv_a_corr(np_arr,period,max_period):
    length = period - 120
    
    # Ensure we're creating arrays of the same length
    ask = np_arr[1][-period:-120]
    ask_shift = np_arr[1][-period+1:-119]
    deriv = (ask_shift - ask)/ask
    
    # Make r the same length as deriv
    price = np_arr[4][-length-1:-1]
    price_shift = np_arr[4][-length:]
    r = (price_shift - price)/price
    
    return spearmanr(deriv, r).correlation