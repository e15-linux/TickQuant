import numpy as np

def deriv_a(np_arr,period,max_period):
    ask = np_arr[1][-120:-1]
    ask_shift = np_arr[1][-120+1:]
    deriv = (ask_shift - ask)/ask
    return np.mean(deriv)