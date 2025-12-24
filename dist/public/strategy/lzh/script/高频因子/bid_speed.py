import pandas as pd
import numpy as np


def bid_speed(np_arr,period,max_period):

    bid = np_arr[0][-period:]
    speed = np.diff(bid)
    return np.sum(speed)