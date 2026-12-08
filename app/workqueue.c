/**
 * @file    workqueue.c
 * @brief   工作队列模块实现（基于 FreeRTOS 队列的工作调度器）
 * @note    实现了生产者-消费者模式：其他任务通过 workqueue_run 投递工作，
 *           后台 work_func 任务从队列取出并执行，实现异步任务调度。
 */

/* 引入本模块对应的头文件（函数声明、类型定义等） */
#include "workqueue.h"
/* 引入 FreeRTOS 内核头文件（基础类型、配置宏等） */
#include "FreeRTOS.h"
/* 引入 FreeRTOS 任务管理头文件（xTaskCreate 等 API） */
#include "task.h"
/* 引入 FreeRTOS 队列管理头文件（xQueueCreate、xQueueSend、xQueueReceive 等 API） */
#include "queue.h"


/* 静态全局队列句柄：内部使用的工作队列，仅本文件可见 */
static QueueHandle_t workqueue;

/**
 * @brief  工作队列消息体
 * @note   将待执行的工作函数与其参数打包，通过队列传递
 */
typedef struct
{
	/* 指向要执行的工作函数（回调函数指针） */
	work_t work;
	/* 传递给工作函数的参数（通用指针，可指向任意类型数据） */
	void *param;
} workqueue_msg_t;

/**
 * @brief   工作队列处理任务（FreeRTOS Task）
 * @param   param   任务参数（本任务未使用，始终为 NULL）
 * @note    此任务无限循环，阻塞等待队列消息，收到后立即执行工作函数。
 *          使用 portMAX_DELAY 无限等待，没有消息时任务挂起，不消耗 CPU。
 */
void work_func(void *param)
{
	/* 定义局部消息变量，用于接收队列中的数据 */
	workqueue_msg_t msg;

	/* 无限循环——后台任务持续等待并处理投递的工作 */
	while(1)
	{
		/* 阻塞等待从工作队列接收消息（无限等待，直到有消息到达） */
		xQueueReceive(workqueue, &msg, portMAX_DELAY);
		/* 取出消息后，调用工作函数并传入参数，执行实际业务逻辑 */
		msg.work(msg.param);
	}
}

/**
 * @brief   工作队列初始化
 * @note    创建 FreeRTOS 队列和后台处理任务。必须在调度器启动前调用。
 *          队列长度 16，意味着最多同时积压 16 个待处理的工作。
 */
void workqueue_init(void)
{
	/* 创建消息队列：容量 16，每个元素大小为 workqueue_msg_t 结构体大小 */
	workqueue = xQueueCreate(16, sizeof(workqueue_msg_t));
	/* 断言队列创建成功——内存不足时程序在此处停止，便于调试 */
	configASSERT(workqueue);
	/* 创建工作队列处理任务：栈大小 1024 字，优先级 5，无需参数 */
	xTaskCreate(work_func, "work", 1024, NULL, 5, NULL);
}

/**
 * @brief   向工作队列投递一个待执行的工作
 * @param   work    要执行的工作函数指针
 * @param   param   传递给工作函数的参数（可选，可为 NULL）
 * @note    生产者接口：任意任务调用此函数将工作投递到队列。
 *          使用 portMAX_DELAY 无限等待，队列满时阻塞调用者。
 */
void workqueue_run(work_t work, void *param)
{
	/* 断言队列已初始化（防止在初始化前调用） */
	configASSERT(workqueue);
	/* 构造消息：填充工作函数指针和参数 */
	workqueue_msg_t msg;
	msg.work = work;
	msg.param = param;
	/* 将消息发送到工作队列（无限等待直到队列有空间） */
	xQueueSend(workqueue, &msg, portMAX_DELAY);
}
