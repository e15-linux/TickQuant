import numpy as np

def pfair(np_arr, period, max_period):
    bid = np_arr[0][-period:]
    ask = np_arr[1][-period:]
    mid = (bid + ask) / 2
    vb = np_arr[2][-period:]
    va = np_arr[3][-period:]
    valid_indices = np.where((vb + va) > 0)[0]
    if len(valid_indices) == 0:
        return 0  # 防止空数组导致的错误
    
    valid_vb = vb[valid_indices]
    valid_va = va[valid_indices]
    lob = (valid_vb - valid_va) / (valid_vb + valid_va)
    
    # 使用实际价差而不是固定值
    #Sp = (ask[valid_indices] - bid[valid_indices])
    Sp = 10000 * 0.02 * 1000
    big = (Sp)/2
    #weights = get_decay_weights(len(valid_indices), decay_factor=-1.2)
    theta = 0.6*big +4000
    pfair = mid[valid_indices] + theta*(lob*lob+1)*lob/2
    #weighted_pfair = np.average(pfair, weights=weights)

    return (np.mean(pfair)-np_arr[4][-1])*10000/np_arr[4][-1]