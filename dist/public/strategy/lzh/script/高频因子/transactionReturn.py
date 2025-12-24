import numpy as np

def transactionReturn(np_arr, period, max_period):
    bid = np_arr[0][-period:]
    ask = np_arr[1][-period:]
    mid = (bid + ask) / 2
    iTurnover = np_arr[5][-period:]
    iVolume = np_arr[6][-period:]

    valid_indices = np.where(iVolume > 0)[0]
    if len(valid_indices) == 0:
        return 0
    TP = iTurnover[valid_indices] / iVolume[valid_indices]
    TR = (mid[valid_indices]-TP) / TP
    return np.mean(TR)