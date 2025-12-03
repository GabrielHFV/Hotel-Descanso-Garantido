#ifndef HOTEL_H
#define HOTEL_H

#include <time.h>

// Protótipos das funções públicas que serão usadas pela `main.c`.
void cadastrar_cliente(void);
void cadastrar_funcionario(void);
void cadastrar_quarto(void);
void cadastrar_estadia(void);
void dar_baixa_estadia(void);
void pesquisa_cliente_interface(void);
void pesquisa_funcionario_interface(void);
void listar_estadias_cliente(void);

#endif // HOTEL_H
