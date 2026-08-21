/*
 * Copyright 2015 Ettus Research LLC
 * Copyright 2018 Ettus Research, a National Instruments Company
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <uhd.h>

#include "getopt.h"

#include <math.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <complex.h>
#include <liquid/liquid.h>

#define EXECUTE_OR_GOTO(label, ...) \
    if (__VA_ARGS__) {              \
        return_code = EXIT_FAILURE; \
        goto label;                 \
    }

#define MAXN 7 // максимальное количество вершин

typedef struct {
    int *data;
    int size;
    int capacity;
} Vector;

void vec_init(Vector *);
int vec_push(Vector *, int);
int vec_get(Vector *, int);
void vec_free(Vector *);
void init_graph();
void free_graph();
void print_graph();

Vector G[MAXN];
int queue[MAXN];      // очередь для bfs
int L = 0, R = 0;     // размер очереди
bool visited[MAXN];   // для каждой вершины мы будем хранить были ли мы в ней или нет (Добавили ли её в очередь или нет)
int dist[MAXN];       // массив для расстояний до данной вершины из начала
int parent[MAXN];     // хранит в себе откуда мы пришли
int n;

int queue_size(){    // возвращает размер очереди
    return R - L;
}

void queue_push(int x){ // положить эл-т в очередь
    queue[R++] = x;
}

int queue_pop(){        // возвращает число первое из очереди
    return queue[L++];
}

void bfs(int v){
    visited[v] = true; // отмечаем, что вершину v положили в очередь
    queue_push(v);     // собственно, кладём её в очередь
    dist[v] = 0;       // расстояние до неё 0
    while(queue_size() > 0){ // в цикле пока размер очереди больше нуля
        int x = queue_pop(); // достанем очередную вершину
        for(int i=0; i < G[x].size; ++i)   // переберём какие вершины из неё доступны (все вершины, которые у нее в списке смежности)
            if (!visited[G[x].data[i]]){     // если они не посещены (если они не добавлены в очередь фактически)
                visited[G[x].data[i]] = true; // то положим их в очередь
                queue_push(G[x].data[i]);     // добавим в очередь
                dist[G[x].data[i]] = dist[x] + 1; // и расстояние до неё это расстояние до x плюс 1
                parent[G[x].data[i]] = x;         // запоминаем, что мы пришли из x
            }
    }
}

int input_data[MAXN][MAXN] = {
    {0, 1, 0, 0, 1},
    {1, 0, 1, 0, 0},
	{0, 1, 0, 0, 0},
	{0, 0, 0, 0, 0},
	{1, 0, 0, 0, 0},
};

// Структура полезной нагрузки
typedef struct {
    uint8_t src_addr;      // Адрес источника (1 байт)
    uint8_t rel_addr;      // Адрес ретранслятора (1 байт)
    uint8_t dst_addr;      // Адрес получателя (1 байт)
    uint8_t msg_type;      // Тип сообщения (1 байт)
    uint8_t msg_len;       // Длина данных (1 байт)
    uint8_t data[59];      // Сами данные (до 60 байт)
} __attribute__((packed)) message_t;

void print_help(void)
{
    fprintf(stderr,
        "tx_samples_c - A simple TX example using UHD's C API\n\n"

        "Options:\n"
        "    -a (device args)\n"
        "    -f (frequency in Hz)\n"
        "    -r (sample rate in Hz)\n"
        "    -g (gain)\n"
        "    -n (number of samples to transmit)\n"
        "    -v (enable verbose prints)\n"
        "    -h (print this help message)\n");
}

bool stop_signal_called = false;

void sigint_handler(int code)
{
    (void)code;
    stop_signal_called = true;
}

int main(int argc, char* argv[])
{
    // Формирование сообщения
    message_t msg;
    msg.src_addr = 0x01;      // Мой адрес
    
    msg.dst_addr = 0x03;      // Адрес получателя
    msg.msg_type = 0x01;      // Тип: текстовое сообщение
    msg.msg_len = strlen("Hello, World!");
    strcpy((char*)msg.data, "Hello, World!");
    
    // allocate memory for arrays
    unsigned char header[8];                    // data header
    unsigned char payload[64];                  // data payload
    unsigned int  buf_len = LIQUID_FRAME64_LEN; // length of frame
    float complex buf[buf_len];                 // sample buffer

    init_graph();

    // и начинаем читать матрицу смежностси
    for(int i = 0; i < MAXN; i++) // в каждой строке
		for(int j = 0; j < MAXN; j++){ // в каждом столбце
			int a=input_data[i][j];
			if(a==1)
				vec_push(&G[i], j);
		}

	// print_graph();

	int start=3, finish=5; // начальная и конечная вершины
	--start; --finish;
	// запускаем bfs
    bfs(start);

    bool flag = false; // для того чтобы присвоить адреса

    // после того как мы его запустили, по идее мы должны были добраться до финиша
    if (!visited[finish]) // но если финиш не посещённая вершина
        printf("-1\n");
    else{
        //cout << dist[finish] << endl; // иначе просто выводим расстояние
		printf("%d\n", dist[finish]);
		
        if (dist[finish] == 0) // если оно равно нулю
            return 0; // то на этом всё и мы можем спокойно выйти из программы и закончить её
        // но если не 0
        // vector<int> path = {finish}; // изначально положим в него только конечную вершину
        flag=true;
        Vector path;
		vec_init(&path);
        vec_push(&path, finish);
		while(finish != start){ // а затем в цикле пока конечная вершина не равна начальной
            // будем смотреть откуда мы в неё пришли
            finish = parent[finish];
            // path.push_back(finish); // и эту вершину в path добавлять
			vec_push(&path, finish);
            // тогда в этом векторе path накопятся последняя вершина, предпоследняя вершина, предпредпоследняя вершина и так до 100 
        }
        // всё что в конце надо сделать это вывести этот список задом наперёд
        for(int i = path.size - 1; i >= 0; i--){
            // cout << path[i]+1 << ' '; 
			printf("%d ", vec_get(&path, i)+1);
		}
        printf("\n");
        printf("debug: %d\n", vec_get(&path, path.size - 2)+1);

        //------------------------------------------------------------------------------
        if(flag){
            msg.src_addr = (uint8_t)vec_get(&path, path.size - 1)+1;
            msg.rel_addr = (uint8_t)vec_get(&path, path.size - 2)+1;
            msg.dst_addr = (uint8_t)vec_get(&path, 0)+1;
        }
        //------------------------------------------------------------------------------

        // cout << endl;
		printf("\n");

        // Освобождаем память
        vec_free(&path);
    }

    // create frame generator
    framegen64 fg = framegen64_create();
    // framegen64_print(fg);
#if 0
    // initialize header, payload
    for (unsigned int i=0; i<8; i++)
        header[i] = i;
    payload[0] = 0x54;
    payload[1] = 0x45;
    payload[2] = 0x53;
    payload[3] = 0x54;
    payload[60] = 0x54;
    payload[61] = 0x45;
    payload[62] = 0x53;
    payload[63] = 0x54;
    for (unsigned int i=4; i<60; i++)
        payload[i] = rand() & 0xff;
#endif

    // Заполнение payload
    memcpy(payload, &msg, sizeof(msg));
    for (int i = sizeof(msg); i < 64; i++) {
        payload[i] = 0;  // Заполняем нулями
    }

    // execute generator and assemble the frame
    framegen64_execute(fg, header, payload, buf);

    // print a few of the generated frame samples to the screen
    for (unsigned int i=0; i<10; i++)
        printf("%3u : %12.8f + j*%12.8f\n", i, crealf(buf[i]), cimagf(buf[i]));
    
    int option               = 0;
    double freq              = 2e9;
    double rate              = 1e6;
    double gain              = 0;
    char* device_args        = NULL;
    size_t channel           = 0;
    uint64_t total_num_samps = 0;
    bool verbose             = false;
    int return_code          = EXIT_SUCCESS;
    char error_string[512];

    // Process options
    while ((option = getopt(argc, argv, "a:f:r:g:n:vh")) != -1) {
        switch (option) {
            case 'a':
                device_args = strdup(optarg);
                break;

            case 'f':
                freq = atof(optarg);
                break;

            case 'r':
                rate = atof(optarg);
                break;

            case 'g':
                gain = atof(optarg);
                break;

            case 'n':
                total_num_samps = atoll(optarg);
                break;

            case 'v':
                verbose = true;
                break;

            case 'h':
                print_help();
                goto free_option_strings;

            default:
                print_help();
                return_code = EXIT_FAILURE;
                goto free_option_strings;
        }
    }

    if (!device_args)
        device_args = strdup("");

    // Create USRP
    uhd_usrp_handle usrp;
    fprintf(stderr, "Creating USRP with args \"%s\"...\n", device_args);
    EXECUTE_OR_GOTO(free_option_strings, uhd_usrp_make(&usrp, device_args))

    // Create TX streamer
    uhd_tx_streamer_handle tx_streamer;
    EXECUTE_OR_GOTO(free_usrp, uhd_tx_streamer_make(&tx_streamer))

    // Create TX metadata
    uhd_tx_metadata_handle md;
    EXECUTE_OR_GOTO(
        free_tx_streamer, uhd_tx_metadata_make(&md, false, 0, 0.1, true, false))

    // Create other necessary structs
    uhd_tune_request_t tune_request = {.target_freq = freq,
        .rf_freq_policy                             = UHD_TUNE_REQUEST_POLICY_AUTO,
        .dsp_freq_policy                            = UHD_TUNE_REQUEST_POLICY_AUTO};
    uhd_tune_result_t tune_result;

    uhd_stream_args_t stream_args = {.cpu_format = "fc32",
        .otw_format                              = "sc16",
        .args                                    = "",
        .channel_list                            = &channel,
        .n_channels                              = 1};

    size_t samps_per_buff;
    float* buff            = NULL;
    const void** buffs_ptr = NULL;

    // Set rate
    fprintf(stderr, "Setting TX Rate: %f...\n", rate);
    EXECUTE_OR_GOTO(free_tx_metadata, uhd_usrp_set_tx_rate(usrp, rate, channel))

    // See what rate actually is
    EXECUTE_OR_GOTO(free_tx_metadata, uhd_usrp_get_tx_rate(usrp, channel, &rate))
    fprintf(stderr, "Actual TX Rate: %f...\n\n", rate);

    // Set gain
    fprintf(stderr, "Setting TX Gain: %f db...\n", gain);
    EXECUTE_OR_GOTO(free_tx_metadata, uhd_usrp_set_tx_gain(usrp, gain, 0, ""))

    // See what gain actually is
    EXECUTE_OR_GOTO(free_tx_metadata, uhd_usrp_get_tx_gain(usrp, channel, "", &gain))
    fprintf(stderr, "Actual TX Gain: %f...\n", gain);

    // Set frequency
    fprintf(stderr, "Setting TX frequency: %f MHz...\n", freq / 1e6);
    EXECUTE_OR_GOTO(free_tx_metadata,
        uhd_usrp_set_tx_freq(usrp, &tune_request, channel, &tune_result))

    // See what frequency actually is
    EXECUTE_OR_GOTO(free_tx_metadata, uhd_usrp_get_tx_freq(usrp, channel, &freq))
    fprintf(stderr, "Actual TX frequency: %f MHz...\n", freq / 1e6);

    // Set up streamer
    stream_args.channel_list = &channel;
    EXECUTE_OR_GOTO(
        free_tx_streamer, uhd_usrp_get_tx_stream(usrp, &stream_args, tx_streamer))

    // Set up buffer
    EXECUTE_OR_GOTO(
        free_tx_streamer, uhd_tx_streamer_max_num_samps(tx_streamer, &samps_per_buff))
    fprintf(stderr, "Buffer size in samples: %zu\n", samps_per_buff);
    buff      = calloc(samps_per_buff * 2, sizeof(float));
    buffs_ptr = (const void**)&buff;
    size_t i  = 0;
    size_t j  = 0;
    for (i = 0; i < (samps_per_buff * 2); i += 2) {
        
        if(j<LIQUID_FRAME64_LEN){
            buff[i]     = crealf(buf[j]);
            buff[i + 1] = cimagf(buf[j++]);
        }else{
            buff[i]     = 0.0f;
            buff[i + 1] = 0.0f;
        }
    }

    // print a few of the generated frame samples to the screen
    for (unsigned int i=0; i<20; i+=2)
        printf("%3u : %12.8f + j*%12.8f\n", i, buff[i], buff[i+1]);

    // Ctrl+C will exit loop
    signal(SIGINT, &sigint_handler);
    fprintf(stderr, "Press Ctrl+C to stop streaming...\n");

    // Actual streaming
    uint64_t num_acc_samps = 0;
    size_t num_samps_sent  = 0;

    while (1) {
        if (stop_signal_called)
            break;
        if (total_num_samps > 0 && num_acc_samps >= total_num_samps)
            break;

        EXECUTE_OR_GOTO(free_buff,
            uhd_tx_streamer_send(
                tx_streamer, buffs_ptr, samps_per_buff, &md, 0.1, &num_samps_sent))

        num_acc_samps += num_samps_sent;

        if (verbose) {
            fprintf(stderr, "Sent %zu samples\n", num_samps_sent);
        }
    }

free_buff:
    free(buff);
    // destroy objects
    framegen64_destroy(fg);
    free_graph();

	printf("done.\n");
    printf("done.\n");

free_tx_streamer:
    if (verbose) {
        fprintf(stderr, "Cleaning up TX streamer.\n");
    }
    uhd_tx_streamer_free(&tx_streamer);

free_tx_metadata:
    if (verbose) {
        fprintf(stderr, "Cleaning up TX metadata.\n");
    }
    uhd_tx_metadata_free(&md);

free_usrp:
    if (verbose) {
        fprintf(stderr, "Cleaning up USRP.\n");
    }
    if (return_code != EXIT_SUCCESS && usrp != NULL) {
        uhd_usrp_last_error(usrp, error_string, 512);
        fprintf(stderr, "USRP reported the following error: %s\n", error_string);
    }
    uhd_usrp_free(&usrp);

free_option_strings:
    if (device_args)
        free(device_args);

    fprintf(stderr, (return_code ? "Failure\n" : "Success\n"));

    return return_code;
}

// Инициализация
void vec_init(Vector *v) {
    v->data = NULL;
    v->size = 0;
    v->capacity = 0;
}

// Добавление элемента
int vec_push(Vector *v, int value) {
    if (v->size >= v->capacity) {
        int new_cap = v->capacity ? v->capacity * 2 : 4;
        int *new_data = realloc(v->data, new_cap * sizeof(int));
        if (!new_data) return -1;  // Ошибка памяти
        v->data = new_data;
        v->capacity = new_cap;
    }
    v->data[v->size++] = value;
    return 0;
}

// Получение элемента
int vec_get(Vector *v, int index) {
    return v->data[index];
}

// Очистка
void vec_free(Vector *v) {
    if (v->data != NULL) {
        free(v->data);
        v->data = NULL;
    }
    v->size = 0;
    v->capacity = 0;
}

void init_graph() {
    for (int i = 0; i < MAXN; i++) {
        vec_init(&G[i]);
    }
}

// Освобождение памяти
void free_graph() {
    for (int i = 0; i < MAXN; i++) {
        vec_free(&G[i]);
    }
}

// Обход
void print_graph() {
    for (int i = 0; i < MAXN; i++) {
        printf("%d: ", i);
        for (int j = 0; j < G[i].size; j++) {
            printf("%d ", vec_get(&G[i], j));
        }
        printf("\n");
    }
}