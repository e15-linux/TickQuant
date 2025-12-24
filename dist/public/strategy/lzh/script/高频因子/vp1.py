import numpy as np


def vp1(np_arr, period, ma_period):
    volumes = np_arr[6][-period:]
    prices = (np_arr[0][-period:]+np_arr[1][-period:])/2
    return np.corrcoef(volumes, prices)[0, 1]