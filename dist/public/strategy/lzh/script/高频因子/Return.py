import numpy as np

def calculate_Return(np_arr, period ,max_period):
    price = np_arr[0][-period-1:]
    return np.log(price[-1]/price[1])
