import numpy as np
import pandas as pd


def pmid(np_arr, period, max_period):
    bid = np_arr[0][-period:]
    ask = np_arr[1][-period:]
    mid = (bid + ask) / 2
    vb = np_arr[2][-period:]
    va = np_arr[3][-period:]
    valid_indices = np.where((vb + va) > 0)[0]
    valid_vb = vb[valid_indices]
    valid_va = va[valid_indices]
    lob = (valid_vb - valid_va) / (valid_vb + valid_va)
    pwid = mid[valid_indices] + (ask[valid_indices] - bid[valid_indices]) * lob
    return (np.mean(pwid)-np_arr[4][-1])*10000/np_arr[4][-1]