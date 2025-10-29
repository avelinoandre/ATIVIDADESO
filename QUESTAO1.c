#include <stdio.h>
#include <stdlib.h>

#define PAGINAS_MEMORIA_VIRTUAL 32
#define FRAMES_MEMORIA_FISICA 4

typedef struct {
    int bit_presenca;
    int numero_frame;
    int bit_modificacao;
} EntradaTabelaPagina;

EntradaTabelaPagina tabela_paginas[PAGINAS_MEMORIA_VIRTUAL];
int memoria_fisica[FRAMES_MEMORIA_FISICA];
int tabela_frames[FRAMES_MEMORIA_FISICA];
int espaco_troca[PAGINAS_MEMORIA_VIRTUAL];

int ponteiro_fifo = 0;
int contador_falhas_pagina = 0;

void inicializar_gerenciador_memoria();
void acessar_memoria(int numero_pagina, char tipo_operacao);
void tratar_falha_pagina(int numero_pagina);
void imprimir_estado_memoria();

int main() {
    inicializar_gerenciador_memoria();

    printf("Iniciando simulacao (FIFO).\n");
    printf("Memoria Virtual: %d paginas\n", PAGINAS_MEMORIA_VIRTUAL);
    printf("Memoria Fisica: %d frames\n\n", FRAMES_MEMORIA_FISICA);

    acessar_memoria(0, 'R');
    acessar_memoria(1, 'W');
    acessar_memoria(2, 'R');
    acessar_memoria(3, 'W');
    imprimir_estado_memoria();

    acessar_memoria(1, 'R');
    imprimir_estado_memoria();

    acessar_memoria(4, 'R');
    imprimir_estado_memoria();

    acessar_memoria(0, 'R');
    imprimir_estado_memoria();

    acessar_memoria(3, 'R');
    acessar_memoria(2, 'R');
    acessar_memoria(4, 'W');
    imprimir_estado_memoria();

    acessar_memoria(5, 'R');
    imprimir_estado_memoria();

    printf("Total de Falhas de Pagina: %d\n", contador_falhas_pagina);

    return 0;
}

void inicializar_gerenciador_memoria() {
    contador_falhas_pagina = 0;
    ponteiro_fifo = 0;

    for (int i = 0; i < PAGINAS_MEMORIA_VIRTUAL; i++) {
        tabela_paginas[i].bit_presenca = 0;
        tabela_paginas[i].numero_frame = -1;
        tabela_paginas[i].bit_modificacao = 0;
        espaco_troca[i] = i * 10;
    }

    for (int i = 0; i < FRAMES_MEMORIA_FISICA; i++) {
        memoria_fisica[i] = -1;
        tabela_frames[i] = -1;
    }
}

void acessar_memoria(int numero_pagina, char tipo_operacao) {
    if (numero_pagina < 0 || numero_pagina >= PAGINAS_MEMORIA_VIRTUAL) {
        printf("ERRO: Acesso a pagina virtual invalida %d.\n", numero_pagina);
        return;
    }

    printf("Acesso: %c na Pagina %d\n", tipo_operacao, numero_pagina);

    if (tabela_paginas[numero_pagina].bit_presenca == 1) {
        int frame = tabela_paginas[numero_pagina].numero_frame;
        printf("   HIT: Pagina %d no Frame %d\n", numero_pagina, frame);

        if (tipo_operacao == 'W') {
            tabela_paginas[numero_pagina].bit_modificacao = 1;
            memoria_fisica[frame] = numero_pagina * 10 + 1;
            printf("   Escrita: Pagina %d (Modificado=1)\n", numero_pagina);
        }
    } else {
        printf("   FALHA DE PAGINA: Pagina %d\n", numero_pagina);
        contador_falhas_pagina++;

        tratar_falha_pagina(numero_pagina);

        if (tipo_operacao == 'W') {
            int frame = tabela_paginas[numero_pagina].numero_frame;
            tabela_paginas[numero_pagina].bit_modificacao = 1;
            memoria_fisica[frame] = numero_pagina * 10 + 1;
            printf("   Escrita (pos-falha): Pagina %d (Modificado=1)\n", numero_pagina);
        }
    }
}

void tratar_falha_pagina(int numero_pagina) {
    int frame_vitima = ponteiro_fifo;
    int pagina_vitima = tabela_frames[frame_vitima];

    if (pagina_vitima != -1) {
        printf("   Substituicao FIFO: Vitima P%d (Frame %d)\n", pagina_vitima, frame_vitima);

        if (tabela_paginas[pagina_vitima].bit_modificacao == 1) {
            printf("   SWAP OUT: Pagina %d (suja) para disco\n", pagina_vitima);
            espaco_troca[pagina_vitima] = memoria_fisica[frame_vitima];
        }

        tabela_paginas[pagina_vitima].bit_presenca = 0;
        tabela_paginas[pagina_vitima].numero_frame = -1;
        tabela_paginas[pagina_vitima].bit_modificacao = 0;
    } else {
        printf("   Frame %d livre.\n", frame_vitima);
    }

    printf("   SWAP IN: Pagina %d para Frame %d\n", numero_pagina, frame_vitima);

    memoria_fisica[frame_vitima] = espaco_troca[numero_pagina];
    tabela_paginas[numero_pagina].bit_presenca = 1;
    tabela_paginas[numero_pagina].numero_frame = frame_vitima;
    tabela_frames[frame_vitima] = numero_pagina;

    ponteiro_fifo = (ponteiro_fifo + 1) % FRAMES_MEMORIA_FISICA;
}

void imprimir_estado_memoria() {
    printf("Estado Memoria Fisica:\n");
    for (int i = 0; i < FRAMES_MEMORIA_FISICA; i++) {
        int pagina = tabela_frames[i];
        if (pagina != -1) {
            printf("   Frame %d: Pagina %d (Mod: %d)\n",
                   i, pagina, tabela_paginas[pagina].bit_modificacao);
        } else {
            printf("   Frame %d: [Vazio]\n", i);
        }
    }
    printf("\n");
}