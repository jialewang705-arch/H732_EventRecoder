# 协议设计草案
尚未冻结，未实现；M1时确定字节序、长度上限、校验覆盖与测试向量。

建议公共字段：magic、version、device_id、boot_id、packet_seq、payload_length、config_version、source_kind。
source_kind至少区分synthetic和sensor；日志与导出文件继承该标记。
样本字段候选：source_id、sample_seq、时间戳、原始测量值、状态、CRC。
每层序号作用要分开：采样完整性不等同网络完整性。
设备重启、序号回绕、丢包、重复、乱序分别规定行为。

不要直接memcpy发送C结构体，必须处理填充、对齐和端序。
解析器先校验长度再访问字段，未知版本明确拒绝或降级，不能越界。
MCU与PC时钟不能直接相减称“端到端延迟”。初期分别测内部延迟，跨端时间映射注明误差；RTT不等于单向延迟。
UDP只提供数据面候选；可靠事件导出和控制确认要另设计，不能声称UDP天然不丢包。
