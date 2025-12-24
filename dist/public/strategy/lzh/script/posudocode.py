import numpy as np

def update_and_calculate_percentiles(data_array: np.ndarray, new_number: float, min_length: int = 70000):
    """
    更新一个numpy数组，移除第一个元素，追加添加了微小随机噪声的新元素，
    然后计算分位数。

    参数:
    data_array (np.ndarray): 输入的numpy数组。
    new_number (float): 要追加到数组末尾的数字。
    min_length (int): 数组需要达到的最小长度才能进行操作。默认为70000。

    返回:
    tuple or None: 如果数组长度不足，返回None。
                   否则返回(updated_array, percentiles_dict)
    """
    current_length = len(data_array)

    if current_length < min_length:
        return None

    # 给新数字添加微小的随机噪声
    random_noise = np.random.random() * 1e-18
    noisy_new_number = new_number + random_noise
    
    # 更新数组
    updated_array = np.append(data_array[1:], noisy_new_number)
    
    percentiles_dict = {
        'percentile_90': np.nan,
        'percentile_80': np.nan,
        'percentile_20': np.nan,
        'percentile_10': np.nan
    }

    if updated_array.size == 0:
        return updated_array, percentiles_dict # 返回空的数组和包含NaN的字典

    # 计算分位数
    percentiles_dict['percentile_90'] = np.percentile(updated_array, 90)
    percentiles_dict['percentile_80'] = np.percentile(updated_array, 80)
    percentiles_dict['percentile_20'] = np.percentile(updated_array, 20)
    percentiles_dict['percentile_10'] = np.percentile(updated_array, 10)

    return percentiles_dict