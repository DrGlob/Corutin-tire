#include "corobus.h"
#include <stdio.h>

int main() {
    struct coro_bus *bus = coro_bus_new();
    if (!bus) {
        printf("Ошибка создания шины: %d\n", coro_bus_errno());
        return 1;
    }
    
    printf("Шина создана. Открываем канал...\n");
    
    int chan1 = coro_bus_channel_open(bus, 10); // канал на 10 сообщений
    if (chan1 >= 0) {
        printf("Канал %d открыт успешно!\n", chan1);
    } else {
        printf("Ошибка открытия канала: %d\n", coro_bus_errno());
    }
    
    // Тест reuse логики
    int chan2 = coro_bus_channel_open(bus, 5);
    printf("Второй канал: %d\n", chan2);
    
    coro_bus_delete(bus);
    printf("Тест завершен\n");
    return 0;
}