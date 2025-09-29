#include "corobus.h"

#include "libcoro.h"
#include "rlist.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

struct data_vector {
	unsigned *data;
	size_t size;
	size_t capacity;
};



// #if 0 /* Uncomment this if want to use */

/** Append @a count messages in @a data to the end of the vector. */
static void
data_vector_append_many(struct data_vector *vector,
	const unsigned *data, size_t count)
{
	if (vector->size + count > vector->capacity) {
		if (vector->capacity == 0)
			vector->capacity = 4;
		else
			vector->capacity *= 2;
		if (vector->capacity < vector->size + count)
			vector->capacity = vector->size + count;
		vector->data = realloc(vector->data,
			sizeof(vector->data[0]) * vector->capacity);
	}
	memcpy(&vector->data[vector->size], data, sizeof(data[0]) * count);
	vector->size += count;
}

/** Append a single message to the vector. */
static void
data_vector_append(struct data_vector *vector, unsigned data)
{
	data_vector_append_many(vector, &data, 1);
}

/** Pop @a count of messages into @a data from the head of the vector. */
static void
data_vector_pop_first_many(struct data_vector *vector, unsigned *data, size_t count)
{
	assert(count <= vector->size);
	memcpy(data, vector->data, sizeof(data[0]) * count);
	vector->size -= count;
	memmove(vector->data, &vector->data[count], vector->size * sizeof(vector->data[0]));
}

/** Pop a single message from the head of the vector. */
static unsigned
data_vector_pop_first(struct data_vector *vector)
{
	unsigned data = 0;
	data_vector_pop_first_many(vector, &data, 1);
	return data;
}
// #endif

/**
 * One coroutine waiting to be woken up in a list of other
 * suspended coros.
 */
struct wakeup_entry {
	struct rlist base;
	struct coro *coro;
};

/** A queue of suspended coros waiting to be woken up. */
struct wakeup_queue {
	struct rlist coros;
};

// #if 0 /* Uncomment this if want to use */

/** Suspend the current coroutine until it is woken up. */
// static void
static void __attribute__((unused))
wakeup_queue_suspend_this(struct wakeup_queue *queue)
{
	struct wakeup_entry entry;
	entry.coro = coro_this();
	rlist_add_tail_entry(&queue->coros, &entry, base);
	coro_suspend();
	rlist_del_entry(&entry, base);
}

/** Wakeup the first coroutine in the queue. */
// static void
static void __attribute__((unused))
wakeup_queue_wakeup_first(struct wakeup_queue *queue)
{
	if (rlist_empty(&queue->coros))
		return;
	struct wakeup_entry *entry = rlist_first_entry(&queue->coros,
		struct wakeup_entry, base);
	coro_wakeup(entry->coro);
}

// #endif

struct coro_bus_channel {
	/** Channel max capacity. */
	size_t size_limit;
	/** Coroutines waiting until the channel is not full. */
	struct wakeup_queue send_queue;
	/** Coroutines waiting until the channel is not empty. */
	struct wakeup_queue recv_queue;
	/** Message queue. */
	struct data_vector data;
};

struct coro_bus {
	struct coro_bus_channel **channels;
	int channel_count;
};

static enum coro_bus_error_code global_error = CORO_BUS_ERR_NONE;

enum coro_bus_error_code
coro_bus_errno(void)
{
	return global_error;
}

void
coro_bus_errno_set(enum coro_bus_error_code err)
{
	global_error = err;
}

struct coro_bus *
coro_bus_new(void)
{
	struct coro_bus *bus = malloc(sizeof(struct coro_bus));
	if (!bus) {
        coro_bus_errno_set(CORO_BUS_ERR_WOULD_BLOCK);
        return NULL;
    }
	bus->channels = NULL;
	bus->channel_count = 0;
	coro_bus_errno_set(CORO_BUS_ERR_WOULD_BLOCK);
    return bus;
}

void
coro_bus_delete(struct coro_bus *bus)
{
	if (!bus) return;

	for (int i = 0; i < bus->channel_count; i++) {
		if (bus->channels[i] != NULL) {
			coro_bus_channel_close(bus, i);
		}
	}

	free(bus->channels);
	free(bus);
}

int
coro_bus_channel_open(struct coro_bus *bus, size_t size_limit)
{
    // 1. Ищем свободный слот (reuse логика)
    int channel_id = -1;
    for (int i = 0; i < bus->channel_count; i++) {
        if (bus->channels[i] == NULL) {
            channel_id = i;
            break;
        }
    }
    
    // 2. Если не нашли свободный слот - расширяем массив
    if (channel_id == -1) {
        int new_count = bus->channel_count == 0 ? 4 : bus->channel_count * 2;
        struct coro_bus_channel **new_channels = realloc(bus->channels, 
            sizeof(struct coro_bus_channel*) * new_count);
        
        if (!new_channels) {
            coro_bus_errno_set(CORO_BUS_ERR_WOULD_BLOCK);
            return -1;
        }
        
        bus->channels = new_channels;
        // Инициализируем новые слоты как NULL
        for (int i = bus->channel_count; i < new_count; i++) {
            bus->channels[i] = NULL;
        }
        
        channel_id = bus->channel_count; // Первый новый слот
        bus->channel_count = new_count;
    }

    // 3. Создаем сам канал
    struct coro_bus_channel *chan = malloc(sizeof(struct coro_bus_channel));
    if (!chan) {
        coro_bus_errno_set(CORO_BUS_ERR_WOULD_BLOCK);
        return -1;
    }
    
    // 4. Инициализируем поля канала
    chan->size_limit = size_limit;
    
    // Инициализируем очереди ожидания
    rlist_create(&chan->send_queue.coros);
    rlist_create(&chan->recv_queue.coros);
    
    // Инициализируем буфер сообщений
    chan->data.data = NULL;
    chan->data.size = 0;
    chan->data.capacity = 0;
    
    // 5. Сохраняем канал в массиве
    bus->channels[channel_id] = chan;
    
    coro_bus_errno_set(CORO_BUS_ERR_WOULD_BLOCK);
    return channel_id;
	/* IMPLEMENT THIS FUNCTION */
	// (void)bus;
	// (void)size_limit;
	// coro_bus_errno_set(CORO_BUS_ERR_NOT_IMPLEMENTED);
	/*
	 * One of the tests will force you to reuse the channel
	 * descriptors. It means, that if your maximal channel
	 * descriptor is N, and you have any free descriptor in
	 * the range 0-N, then you should open the new channel on
	 * that old descriptor.
	 *
	 * A more precise instruction - check if any of the
	 * bus->channels[i] with i = 0 -> bus->channel_count is
	 * free (== NULL). If yes - reuse the slot. Don't grow the
	 * bus->channels array, when have space in it.
	 */
	// return -1;
}

// void
// coro_bus_channel_close(struct coro_bus *bus, int channel)
// {

// 	if (channel < 0 || channel >= bus->channel_count || 
//         bus->channels[channel] == NULL) {
//         return; // Канал уже закрыт или не существует
//     }
    
//     struct coro_bus_channel *chan = bus->channels[channel];
    
//     // 2. Разбудить ВСЕХ ожидающих корутин с ошибкой
//     // Для этого нужно установить специальный флаг или обработать как-то иначе
    
//     // 3. Освободить память буфера сообщений
//     if (chan->data.data != NULL) {
//         free(chan->data.data);
//         chan->data.data = NULL;
//     }
    
//     // 4. Освободить память самого канала
//     free(chan);
    
//     // 5. Пометить слот как свободный
//     bus->channels[channel] = NULL;

	/* IMPLEMENT THIS FUNCTION */
	// (void)bus;
	// (void)channel;
	/*
	 * Be very attentive here. What happens, if the channel is
	 * closed while there are coroutines waiting on it? For
	 * example, the channel was empty, and some coros were
	 * waiting on its recv_queue.
	 *
	 * If you wakeup those coroutines and just delete the
	 * channel right away, then those waiting coroutines might
	 * on wakeup try to reference invalid memory.
	 *
	 * Can happen, for example, if you use an intrusive list
	 * (rlist), delete the list itself (by deleting the
	 * channel), and then the coroutines on wakeup would try
	 * to remove themselves from the already destroyed list.
	 *
	 * Think how you could address that. Remove all the
	 * waiters from the list before freeing it? Yield this
	 * coroutine after waking up the waiters but before
	 * freeing the channel, so the waiters could safely leave?
	 */
// }

void
coro_bus_channel_close(struct coro_bus *bus, int channel)
{
    // 1. Проверить что канал существует
    if (channel < 0 || channel >= bus->channel_count || 
        bus->channels[channel] == NULL) {
        return; // Канал уже закрыт или не существует
    }
    
    struct coro_bus_channel *chan = bus->channels[channel];
    
    // 2. Разбудить ВСЕХ ожидающих в send_queue
    while (!rlist_empty(&chan->send_queue.coros)) {
        struct wakeup_entry *entry = rlist_first_entry(&chan->send_queue.coros,
            struct wakeup_entry, base);
        // Удаляем из списка ПЕРЕД пробуждением (для безопасности)
        rlist_del_entry(entry, base);
        coro_wakeup(entry->coro);
    }
    
    // 3. Разбудить ВСЕХ ожидающих в recv_queue  
    while (!rlist_empty(&chan->recv_queue.coros)) {
        struct wakeup_entry *entry = rlist_first_entry(&chan->recv_queue.coros,
            struct wakeup_entry, base);
        rlist_del_entry(entry, base);
        coro_wakeup(entry->coro);
    }
    
    // 4. Освободить память буфера сообщений
    if (chan->data.data != NULL) {
        free(chan->data.data);
    }
    
    // 5. Освободить память самого канала
    free(chan);
    
    // 6. Пометить слот как свободный
    bus->channels[channel] = NULL;
}

//блокирует корутину если канал полон
int
coro_bus_send(struct coro_bus *bus, int channel, unsigned data)
{
	while (1)
	{
		if (coro_bus_try_send(bus, channel, data) == 0)
            return 0; // Успех!
			//CORO_BUS_ERR_WOULDBLOCK
		if (coro_bus_errno() == CORO_BUS_ERR_WOULD_BLOCK) {
            // Встаем в очередь отправки и засыпаем
            wakeup_queue_suspend_this(&bus->channels[channel]->send_queue);
            // После пробуждения продолжаем цикл
        } else {
            return -1; // Другая ошибка (канал закрыт и т.д.)
        }
	}
	/*
	 * Try sending in a loop, until success. If error, then
	 * check which one is that. If 'wouldblock', then suspend
	 * this coroutine and try again when woken up.
	 *
	 * If see the channel has space, then wakeup the first
	 * coro in the send-queue. That is needed so when there is
	 * enough space for many messages, and many coroutines are
	 * waiting, they would then wake each other up one by one
	 * as lone as there is still space.
	 */
}

int
coro_bus_try_send(struct coro_bus *bus, int channel, unsigned data)
{

	if (channel < 0 || channel >= bus->channel_count || 
        bus->channels[channel] == NULL) {
        coro_bus_errno_set(CORO_BUS_ERR_NO_CHANNEL);
        return -1;
	}

	struct coro_bus_channel *chan = bus->channels[channel];
    
    // 2. Проверить есть ли место
    if (chan->data.size >= chan->size_limit) {
        coro_bus_errno_set(CORO_BUS_ERR_WOULD_BLOCK);
        return -1;
    }
    
    // 3. Добавить сообщение в буфер
    data_vector_append(&chan->data, data);
    
    // 4. Разбудить одного получателя (если есть)
    wakeup_queue_wakeup_first(&chan->recv_queue);
    
    return 0;

	// /* IMPLEMENT THIS FUNCTION */
	// (void)bus;
	// (void)channel;
	// (void)data;
	// /*
	//  * Append data if has space. Otherwise 'wouldblock' error.
	//  * Wakeup the first coro in the recv-queue! To let it know
	//  * there is data.
	//  */
	// coro_bus_errno_set(CORO_BUS_ERR_NOT_IMPLEMENTED);
	// return -1;
}

int
coro_bus_recv(struct coro_bus *bus, int channel, unsigned *data)
{

	while (1) {
		if (coro_bus_try_recv(bus, channel, data) == 0) {
			return 0;
		}

		//CORO_BUS_ERR_WOULDBLOCK
		if (coro_bus_errno() == CORO_BUS_ERR_WOULD_BLOCK) {
            // Встаем в очередь получения и засыпаем
            wakeup_queue_suspend_this(&bus->channels[channel]->recv_queue);
            // После пробуждения продолжаем цикл
        } else {
            return -1; // Другая ошибка
        }

	}

	/* IMPLEMENT THIS FUNCTION */
	// (void)bus;
	// (void)channel;
	// (void)data;
	// coro_bus_errno_set(CORO_BUS_ERR_NOT_IMPLEMENTED);
	// return -1;
}

int // просмотр
coro_bus_try_recv(struct coro_bus *bus, int channel, unsigned *data)
{
	if (data == NULL) {
        coro_bus_errno_set(CORO_BUS_ERR_NONE);
        return -1;
    }
    
    // 2. Проверить что канал существует
    if (channel < 0 || channel >= bus->channel_count || 
        bus->channels[channel] == NULL) {
        coro_bus_errno_set(CORO_BUS_ERR_NO_CHANNEL);  // ← ВАЖНО: NO_CHANNEL
        return -1;
    }

	struct coro_bus_channel *chan = bus->channels[channel];

	if (chan->data.size == 0) {
        // Канал пуст - не блокируемся, просто возвращаем ошибку
        coro_bus_errno_set(CORO_BUS_ERR_WOULD_BLOCK);
        return -1;
    }
	*data = data_vector_pop_first(&chan->data);

	wakeup_queue_wakeup_first(&chan->send_queue);
    return 0;
}


#if NEED_BROADCAST

int
coro_bus_broadcast(struct coro_bus *bus, unsigned data)
{
	/* IMPLEMENT THIS FUNCTION */
	(void)bus;
	(void)data;
	coro_bus_errno_set(CORO_BUS_ERR_NOT_IMPLEMENTED);
	return -1;
}

int
coro_bus_try_broadcast(struct coro_bus *bus, unsigned data)
{
	/* IMPLEMENT THIS FUNCTION */
	(void)bus;
	(void)data;
	coro_bus_errno_set(CORO_BUS_ERR_NOT_IMPLEMENTED);
	return -1;
}

#endif

#if NEED_BATCH

int
coro_bus_send_v(struct coro_bus *bus, int channel, const unsigned *data, unsigned count)
{
	/* IMPLEMENT THIS FUNCTION */
	(void)bus;
	(void)channel;
	(void)data;
	(void)count;
	coro_bus_errno_set(CORO_BUS_ERR_NOT_IMPLEMENTED);
	return -1;
}

int
coro_bus_try_send_v(struct coro_bus *bus, int channel, const unsigned *data, unsigned count)
{
	/* IMPLEMENT THIS FUNCTION */
	(void)bus;
	(void)channel;
	(void)data;
	(void)count;
	coro_bus_errno_set(CORO_BUS_ERR_NOT_IMPLEMENTED);
	return -1;
}

int
coro_bus_recv_v(struct coro_bus *bus, int channel, unsigned *data, unsigned capacity)
{
	/* IMPLEMENT THIS FUNCTION */
	(void)bus;
	(void)channel;
	(void)data;
	(void)capacity;
	coro_bus_errno_set(CORO_BUS_ERR_NOT_IMPLEMENTED);
	return -1;
}

int
coro_bus_try_recv_v(struct coro_bus *bus, int channel, unsigned *data, unsigned capacity)
{
	/* IMPLEMENT THIS FUNCTION */
	(void)bus;
	(void)channel;
	(void)data;
	(void)capacity;
	coro_bus_errno_set(CORO_BUS_ERR_NOT_IMPLEMENTED);
	return -1;
}

#endif
