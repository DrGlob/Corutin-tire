// test_blocking.c - минимальный тест блокировки
#include "corobus.h"
#include "libcoro.h"
#include <stdio.h>

struct test_ctx {
    struct coro_bus *bus;
    int channel;
};

static void *
sender_coro(void *arg)
{
    struct test_ctx *ctx = arg;
    printf("Отправитель: пытаюсь отправить 999\n");
    coro_bus_send(ctx->bus, ctx->channel, 999);
    printf("Отправитель: сообщение отправлено!\n");
    return NULL;
}

static void *
receiver_coro(void *arg) 
{
    struct test_ctx *ctx = arg;
    printf("Получатель: пытаюсь получить сообщение\n");
    unsigned data;
    coro_bus_recv(ctx->bus, ctx->channel, &data);
    printf("Получатель: получил %u!\n", data);
    return NULL;
}

int main()
{
    coro_sched_init();

    struct coro_bus *bus = coro_bus_new();
    int channel = coro_bus_channel_open(bus, 1); // канал на 1 сообщение

    struct test_ctx ctx = {bus, channel};
    // Создаем корутины в обратном порядке для демонстрации блокировки
    struct coro *receiver = coro_new(receiver_coro, &ctx);
    struct coro *sender = coro_new(sender_coro, &ctx);
    // Запускаем планировщик

    coro_sched_run();

    coro_join(sender);
    coro_join(receiver);
    coro_bus_delete(bus);
    return 0;
}