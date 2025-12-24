import numpy as np

def price_diff1(np_arr,period,max_period):
    price = np_arr[4]
    return price[-1] - price[-2]

def price_diff2(np_arr,period,max_period):
    price = np_arr[4][-3:]
    diff = np.diff(price)
    return np.mean(diff)

def price_diff4(np_arr,period,max_period):
    price = np_arr[4][-5:]
    diff = np.diff(price)
    return np.mean(diff)

def price_diff8(np_arr,period,max_period):
    price = np_arr[4][-9:]
    diff = np.diff(price)
    return np.mean(diff)

def pressure_factor(np_arr,period,max_period):
    bid_volume = np_arr[2][-1]
    ask_volume = np_arr[3][-1]
    av = (bid_volume-ask_volume) / (bid_volume + ask_volume)
    return av

def spread(np_arr,period,max_period):
    ask = np_arr[1][-1]
    bid = np_arr[0][-1]
    return ask - bid 

def spread_2(np_arr,period,max_period):
    ask = np_arr[1][-2:]
    bid = np_arr[0][-2:]
    return np.mean(ask - bid)

def spread_4(np_arr,period,max_period):
    ask = np_arr[1][-4:]
    bid = np_arr[0][-4:]
    return np.mean(ask - bid)

def spread_8(np_arr,period,max_period):
    ask = np_arr[1][-8:]
    bid = np_arr[0][-8:]
    return np.mean(ask-bid)

def value_pressure(np_arr,period,max_period):
    ask = np_arr[1][-1]
    bid = np_arr[0][-1]
    bid_volume = np_arr[2][-1]
    ask_volume = np_arr[3][-1]
    return bid*bid_volume - ask*ask_volume

def value_pressure_2(np_arr,period,max_period):
    ask = np_arr[1][-2:]
    bid = np_arr[0][-2:]
    bid_volume = np_arr[2][-2:]
    ask_volume = np_arr[3][-2:]
    return np.mean(bid*bid_volume - ask*ask_volume)

def value_pressure_4(np_arr,period,max_period):
    ask = np_arr[1][-4:]
    bid = np_arr[0][-4:]
    bid_volume = np_arr[2][-4:]
    ask_volume = np_arr[3][-4:]
    return np.mean(bid*bid_volume - ask*ask_volume)

def value_pressure_8(np_arr,period,max_period):
    ask = np_arr[1][-8:]
    bid = np_arr[0][-8:]
    bid_volume = np_arr[2][-8:]
    ask_volume = np_arr[3][-8:]
    return np.mean(bid*bid_volume - ask*ask_volume)

def turnover_return(np_arr,period,max_period):
    Turnover = np_arr[5][-1]
    volume = np_arr[6][-1]
    if volume == 0:
        return 0
    Turnover_return = ((Turnover/volume) - np_arr[4][-1])/ np_arr[4][-1]
    return Turnover_return

def turnover_return_2(np_arr,period,max_period):
    Turnover = np_arr[5][-2:]
    volume = np_arr[6][-2:]
    Turnover_return = (np.mean(Turnover/volume) - np_arr[4][-1])/ np_arr[4][-1]
    return Turnover_return

def turnover_return_4(np_arr,period,max_period):
    Turnover = np_arr[5][-4:]
    volume = np_arr[6][-4:]
    Turnover_return = (np.mean(Turnover/volume) - np_arr[4][-1])/ np_arr[4][-1]
    return Turnover_return

def turnover_return_8(np_arr,period,max_period):
    Turnover = np_arr[5][-8:]
    volume = np_arr[6][-8:]
    Turnover_return = (np.mean(Turnover/volume) - np_arr[4][-1])/ np_arr[4][-1]
    return Turnover_return

def price_pressure(np_arr,period,max_period):
    bid = np_arr[0][-1]
    ask = np_arr[1][-1]
    mid = (bid + ask) / 2
    vb = np_arr[2][-1]
    va = np_arr[3][-1]
    if vb + va == 0:
        return 0
    lob = (vb - va) / (vb + va)
    return mid + 200*(1+lob**2)*lob - np_arr[4][-1]

def price_momentum_1(np_arr,period,max_period):
    return np_arr[4][-1] - np_arr[4][-2]

def price_momentum_2(np_arr,period,max_period):
    return np_arr[4][-1] - np_arr[4][-3]

def price_momentum_4(np_arr,period,max_period):
    return np_arr[4][-1] - np_arr[4][-5]

def price_momentum_8(np_arr,period,max_period):
    return np_arr[4][-1] - np_arr[4][-9]

def bid_momentum_2(np_arr,period,max_period):
    return np_arr[0][-1] - np_arr[0][-3]

def bid_momentum_4(np_arr,period,max_period):
    return np_arr[0][-1] - np_arr[0][-5]

def ask_momentum_2(np_arr,period,max_period):
    return np_arr[1][-1] - np_arr[1][-3]

def ask_momentum_4(np_arr,period,max_period):
    return np_arr[1][-1] - np_arr[1][-5]

def price_vol_10(np_arr,period,max_period):
    price = np_arr[4][-10:]
    return np.std(price)

def price_vol_20(np_arr,period,max_period):
    price = np_arr[4][-20:]
    return np.std(price)

def price_vol_40(np_arr,period,max_period):
    price = np_arr[4][-40:]
    return np.std(price)

def volume_ma2(np_arr,period,max_period):
    volume = np_arr[6][-2:]
    return np.mean(volume)

def volume_ma4(np_arr,period,max_period):
    volume = np_arr[6][-4:]
    return np.mean(volume)

def volume_ma8(np_arr,period,max_period):
    volume = np_arr[6][-8:]
    return np.mean(volume)

def volume_imbalance_ma2(np_arr,period,max_period):
    bid_volume = np_arr[2][-2:]
    ask_volume = np_arr[3][-2:]
    return np.mean((bid_volume - ask_volume)/(bid_volume+ask_volume))

def volume_imbalance_ma4(np_arr,period,max_period):
    bid_volume = np_arr[2][-4:]
    ask_volume = np_arr[3][-4:]
    return np.mean((bid_volume - ask_volume)/(bid_volume+ask_volume))

def volume_imbalance_ma8(np_arr,period,max_period):
    bid_volume = np_arr[2][-8:]
    ask_volume = np_arr[3][-8:]
    return np.mean((bid_volume - ask_volume)/(bid_volume+ask_volume))