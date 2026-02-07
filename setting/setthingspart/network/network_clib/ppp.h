#ifndef __PPP_H
#define __PPP_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief pppd是否正在运行
 * @return 是返回1，否则返回0
 */
int is_ppp_alive();

/**
 * @brief ppp是否已连接。检查节点注册情况和ip地址
 * @return 是返回1，否则返回0
 */
int is_ppp_connected();

/**
 * @brief 启动pppd
 */
void ppp_start();

/**
 * @brief 停止pppd
 */
void ppp_stop();

#ifdef __cplusplus
}
#endif

#endif  /* __PPP_H */