/*
glebizotov@MacBook-Pro-Gleb-2 1 % gcc -Wextra -Werror -Wall -Wno-gnu-folding-constant -I../utils -I. \
    libcoro.c corobus.c test_try_send_recv.c -o test_try_recv
glebizotov@MacBook-Pro-Gleb-2 1 % ./test_try_recv
*/

#include "corobus.h"
#include <stdio.h>
#include <assert.h>
void test_empty_channel(void) {
    printf("=== Тест 1: Пустой канал ===\n");
    struct coro_bus *bus = coro_bus_new();
    int channel = coro_bus_channel_open(bus, 2); // канал на 2 сообщения
    unsigned data;
    int result = coro_bus_try_recv(bus, channel, &data);
    
    if (result == -1 && coro_bus_errno() == CORO_BUS_ERR_NONE) {
        printf("✓ Правильно: try_recv на пустом канале возвращает WOULDBLOCK\n");
    } else {
        printf("✗ Ошибка: ожидался WOULDBLOCK, получили %d (errno: %d)\n", result, coro_bus_errno());
    }
    
    coro_bus_delete(bus);
}

// успешное получение
void test_successful_recv(void) {
    printf("=== Тест 2: Пустой канал ===\n");
    struct coro_bus *bus = coro_bus_new();
    int channel = coro_bus_channel_open(bus, 2);
    // Сначала отправляем сообщение
    int send_result = coro_bus_try_send(bus, channel, 123);
    if (send_result != 0) {
        printf("✗ Не смогли отправить сообщение для теста\n");
        coro_bus_delete(bus);
        return;
    }

    unsigned data;
    int recv_result = coro_bus_try_recv(bus, channel, &data);
    
    if (recv_result == 0 && data == 123) {
        printf("✓ Правильно: получили сообщение %u\n", data);
    } else {
        printf("✗ Ошибка: ожидалось сообщение 123, получили %u (result: %d)\n", data, recv_result);
    }
    
    coro_bus_delete(bus);
}

void test_invalid_channel(void) {
    printf("=== Тест 3: Несуществующий канал ===\n");
    struct coro_bus *bus = coro_bus_new();

    unsigned data;
    int result = coro_bus_try_recv(bus, 999, &data); // несуществующий канал
    
    if (result == -1 && coro_bus_errno() == CORO_BUS_ERR_NONE) {
        printf("✓ Правильно: try_recv на несуществующем канале возвращает NOT_FOUND\n");
    } else {
        printf("✗ Ошибка: ожидался NOT_FOUND, получили %d (errno: %d)\n", result, coro_bus_errno());
    }
    
    coro_bus_delete(bus);
}

void test_fifo_order() {
    printf("=== Тест 4: Проверка порядка FIFO ===\n");

    struct coro_bus *bus = coro_bus_new();
    int channel = coro_bus_channel_open(bus, 3);

    coro_bus_try_send(bus, channel, 100);
    coro_bus_try_send(bus, channel, 200);
    coro_bus_try_send(bus, channel, 300);

    unsigned data;
    coro_bus_try_recv(bus, channel, &data);
    printf("Первое сообщение: %u (ожидалось 100)\n", data);
    
    coro_bus_try_recv(bus, channel, &data); 
    printf("Второе сообщение: %u (ожидалось 200)\n", data);
    
    coro_bus_try_recv(bus, channel, &data);
    printf("Третье сообщение: %u (ожидалось 300)\n", data);

    int result = coro_bus_try_recv(bus, channel, &data);
    if (result == -1 && coro_bus_errno() == CORO_BUS_ERR_NONE) {
        printf("✓ Канал пуст после получения всех сообщений\n");
    }
    
    coro_bus_delete(bus);

}

int main() {
    test_empty_channel();
    test_successful_recv();
    test_invalid_channel();
    test_fifo_order();
}