/*
  main.c contém apenas o loop do menu principal e chama funções públicas definidas
  em `hotel.c` (protótipos em `hotel.h`). Mantemos a main enxuta para separar
  responsabilidades: `hotel.c` contém a lógica e a manipulação de arquivos.
*/

#include <stdio.h>
#include <stdlib.h>
#include "hotel.h"

// imprime o menu principal (interface textual simples)
void mostrar_menu(void) {
    printf("\n=== Hotel Descanso Garantido - Menu ===\n");
    printf("1 - Cadastrar cliente\n");
    printf("2 - Cadastrar funcionario\n");
    printf("3 - Cadastrar quarto\n");
    printf("4 - Cadastrar estadia\n");
    printf("5 - Dar baixa (checkout) em estadia\n");
    printf("6 - Pesquisar cliente\n");
    printf("7 - Pesquisar funcionario\n");
    printf("8 - Listar estadias de um cliente\n");
    printf("9 - Sair\n");
    printf("Escolha uma opcao: ");
}

int main(void) {
    int opc = 0;
    // loop principal do menu: lê a opção do usuário e delega para as funções
    while (1) {
        mostrar_menu();
        if (scanf("%d", &opc) != 1) break;
        switch (opc) {
            case 1: cadastrar_cliente(); break;               // chama função que grava cliente
            case 2: cadastrar_funcionario(); break;          // chama função que grava funcionário
            case 3: cadastrar_quarto(); break;               // chama função que grava quarto
            case 4: cadastrar_estadia(); break;              // registra nova estadia (reserva)
            case 5: dar_baixa_estadia(); break;              // finaliza estadia e calcula o valor
            case 6: pesquisa_cliente_interface(); break;     // pesquisa por cliente
            case 7: pesquisa_funcionario_interface(); break; // pesquisa por funcionário
            case 8: listar_estadias_cliente(); break;        // lista estadias por cliente
            case 9: printf("Saindo...\n"); exit(0);        // encerra o programa
            default: printf("Opcao invalida.\n"); break;
        }
    }
    return 0;
}
