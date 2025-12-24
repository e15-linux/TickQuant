from ffi_helper import ffi
from ffi_glue import *
import pickle
import json
import os
import sys
from factor import *


script_dir = os.path.dirname(os.path.abspath(__file__))
model_path = os.path.join(script_dir, "lgbm_trading_model.pkl")
json_path = os.path.join(script_dir, "training_results.json")

class StrategyFactor:
    def __init__(self):
        #每天的tick不会超过10万条
        # 定义要计算的不同周期长度
        self.periods = [40]
        # 最大周期长度，决定数据缓存量
        self.max_period = max(self.periods)
        with open(model_path, "rb") as f:
            self.model = pickle.load(f)
        with open(json_path, "r") as f:
            self.result = json.load(f)

        super().__init__()  # 调用父类的构造函数

    def GetPeriods(self):
        return self.periods

    def OnDepth(self,data,msg):
        if data.factor_cache.current_day != msg.data.depth.base.nTradeDay :
            data.factor_cache.data_index = 0
            data.factor_cache.pre_day = data.factor_cache.current_day
            data.factor_cache.current_day = msg.data.depth.base.nTradeDay
            data.factor_cache.pre_price = msg.data.depth.base.nPrice
            data.factor_cache.pre_iTurnover = ffi.cast( "long long",msg.data.depth.base.iTurnover/msg.bundle.ins.info.product.Multiple)
            return None

        data.factor_cache.data[0][data.factor_cache.data_index] = ffi.cast( "double" ,msg.data.depth.base.bid_ask.Bid)
        data.factor_cache.data[1][data.factor_cache.data_index] = ffi.cast( "double" ,msg.data.depth.base.bid_ask.Ask)
        data.factor_cache.data[2][data.factor_cache.data_index] = ffi.cast( "double" ,msg.data.depth.base.bid_ask.BidVolume)
        data.factor_cache.data[3][data.factor_cache.data_index] = ffi.cast( "double" ,msg.data.depth.base.bid_ask.AskVolume)
        data.factor_cache.data[4][data.factor_cache.data_index] = ffi.cast( "double" ,msg.data.depth.base.nPrice)
        data.factor_cache.data[5][data.factor_cache.data_index] = ffi.cast( "double" ,msg.data.depth.base.iTurnover/msg.bundle.ins.info.product.Multiple - data.factor_cache.pre_iTurnover)
        data.factor_cache.data[6][data.factor_cache.data_index] = ffi.cast( "double" ,msg.data.depth.base.tick_volume)
        data.factor_cache.pre_price = msg.data.depth.base.nPrice
        data.factor_cache.pre_iTurnover = ffi.cast( "long long",msg.data.depth.base.iTurnover/msg.bundle.ins.info.product.Multiple)
        #self.pre_mid = (msg.data.depth.base.bid_ask.Bid+msg.data.depth.base.bid_ask.Ask)/2
        data.factor_cache.data_index += 1
        if data.factor_cache.data_index < self.max_period :  # +1是为了确保有足够的数据计算差分
            return None

        if data.factor_cache.data_index > 10240*8 :
            data.factor_cache.data_index = 0
            #正确做法是拷贝最后的self.max_period 条数据到缓冲区头，并且,data.factor_cache.data_index = self.max_period
            return None

        np_arr = []
        np_arr.append(np.frombuffer(ffi.buffer(data.factor_cache.data[0] + data.factor_cache.data_index - self.max_period , self.max_period * ffi.sizeof('double')), dtype=np.double))
        np_arr.append(np.frombuffer(ffi.buffer(data.factor_cache.data[1] + data.factor_cache.data_index - self.max_period , self.max_period * ffi.sizeof('double')), dtype=np.double))
        np_arr.append(np.frombuffer(ffi.buffer(data.factor_cache.data[2] + data.factor_cache.data_index - self.max_period , self.max_period * ffi.sizeof('double')), dtype=np.double))
        np_arr.append(np.frombuffer(ffi.buffer(data.factor_cache.data[3] + data.factor_cache.data_index - self.max_period , self.max_period * ffi.sizeof('double')), dtype=np.double))
        np_arr.append(np.frombuffer(ffi.buffer(data.factor_cache.data[4] + data.factor_cache.data_index - self.max_period , self.max_period * ffi.sizeof('double')), dtype=np.double))
        np_arr.append(np.frombuffer(ffi.buffer(data.factor_cache.data[5] + data.factor_cache.data_index - self.max_period , self.max_period * ffi.sizeof('double')), dtype=np.double))
        np_arr.append(np.frombuffer(ffi.buffer(data.factor_cache.data[6] + data.factor_cache.data_index - self.max_period , self.max_period * ffi.sizeof('double')), dtype=np.double))

        r = factor_analyse(np_arr,self.periods,self.max_period,self.model,self.result)

        return r
        