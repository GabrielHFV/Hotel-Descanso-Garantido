/*
  Implementação das funções do sistema do Hotel.
  Este arquivo contém as funções que manipulam arquivos binários e lógica
  (cadastros, reservas, checkout, buscas). Elas são chamadas por `main.c`.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "hotel.h"

#define NAME_LEN 100
#define ADDR_LEN 150
#define PHONE_LEN 25
#define ROLE_LEN 50

typedef struct {
    int codigo; // código do cliente
    char nome[NAME_LEN];
    char endereco[ADDR_LEN];
    char telefone[PHONE_LEN];
} Cliente;

typedef struct {
    int codigo; // código do funcionário
    char nome[NAME_LEN];
    char telefone[PHONE_LEN];
    char cargo[ROLE_LEN];
    double salario;
} Funcionario;

typedef struct {
    int numero; // número do quarto (chave única)
    int capacidade; // quantidade de hóspedes suportada
    double valor_diaria;
    int status; // 0 = desocupado, 1 = ocupado
} Quarto;

typedef struct {
    int codigo; // código da estadia
    time_t data_entrada; // instante com hora setada (14:00)
    time_t data_saida;   // instante com hora setada (12:00)
    int qtd_diarias;
    int cliente_codigo;
    int quarto_numero;
    int ativa; // 1 = em andamento (ou foi criada), 0 = finalizada (opcional)
} Estadia;

// Nomes dos arquivos onde os registros serão salvos
const char *CLIENTS_FILE = "clients.dat";
const char *EMPLOYEES_FILE = "employees.dat";
const char *ROOMS_FILE = "rooms.dat";
const char *STAYS_FILE = "stays.dat";

// ---------- Funções utilitárias de arquivo (abertura/criação) ----------

/*
  open_file_rw:
  Tenta abrir o arquivo em modo leitura/escrita binário (r+b). Se o arquivo
  não existir, cria-o (w+b). Retorna o ponteiro FILE* ou NULL em caso de erro.
  Usamos essa função sempre que precisamos ler/escrever registros nos arquivos
  binários de registros fixos.
*/
FILE *open_file_rw(const char *filename) {
    FILE *f = fopen(filename, "r+b");
    if (!f) {
        // se não existe, cria o arquivo (garante que os arquivos existem antes de operar)
        f = fopen(filename, "w+b");
    }
    return f;
}

// ---------- Funções para gerar próximos códigos (auto-incremento simples) ----------

int next_client_code() {
    FILE *f = open_file_rw(CLIENTS_FILE);
    if (!f) return 1;
    Cliente tmp;
    int max = 0;
    // percorre todos os registros de cliente para encontrar o maior código
    // (implementar auto-incremento simples baseado no maior já cadastrado)
    while (fread(&tmp, sizeof(Cliente), 1, f) == 1) {
        if (tmp.codigo > max) max = tmp.codigo;
    }
    fclose(f);
    return max + 1;
}

int next_employee_code() {
    FILE *f = open_file_rw(EMPLOYEES_FILE);
    if (!f) return 1;
    Funcionario tmp;
    int max = 0;
    while (fread(&tmp, sizeof(Funcionario), 1, f) == 1) {
        if (tmp.codigo > max) max = tmp.codigo;
    }
    fclose(f);
    return max + 1;
}

int next_stay_code() {
    FILE *f = open_file_rw(STAYS_FILE);
    if (!f) return 1;
    Estadia tmp;
    int max = 0;
    while (fread(&tmp, sizeof(Estadia), 1, f) == 1) {
        if (tmp.codigo > max) max = tmp.codigo;
    }
    fclose(f);
    return max + 1;
}

// ---------- Funções de busca por código ou nome ----------

// Busca cliente por código. Retorna 1 se encontrado e preenche 'out', 0 caso contrário.
int buscar_cliente_por_codigo(int codigo, Cliente *out) {
    FILE *f = open_file_rw(CLIENTS_FILE);
    if (!f) return 0;
    Cliente tmp;
    // lê registro por registro procurando o cliente cujo campo 'codigo' bate
    while (fread(&tmp, sizeof(Cliente), 1, f) == 1) {
        if (tmp.codigo == codigo) {
            // quando encontrado, copia para 'out' (se fornecido) e retorna sucesso
            if (out) *out = tmp;
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

// Busca cliente por nome (substring). Imprime todos que correspondem.
int buscar_cliente_por_nome(const char *nome) {
    FILE *f = open_file_rw(CLIENTS_FILE);
    if (!f) return 0;
    Cliente tmp;
    int found = 0;
    // pesquisa simples por substring: se 'nome' aparece em tmp.nome, imprime o registro
    while (fread(&tmp, sizeof(Cliente), 1, f) == 1) {
        if (strstr(tmp.nome, nome) != NULL) {
            printf("Codigo: %d\nNome: %s\nEndereco: %s\nTelefone: %s\n-------------------\n",
                   tmp.codigo, tmp.nome, tmp.endereco, tmp.telefone);
            found = 1;
        }
    }
    fclose(f);
    return found;
}

// Busca funcionário por código
int buscar_funcionario_por_codigo(int codigo, Funcionario *out) {
    FILE *f = open_file_rw(EMPLOYEES_FILE);
    if (!f) return 0;
    Funcionario tmp;
    while (fread(&tmp, sizeof(Funcionario), 1, f) == 1) {
        if (tmp.codigo == codigo) {
            if (out) *out = tmp;
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

// Busca funcionário por nome (substring). Imprime correspondências.
int buscar_funcionario_por_nome(const char *nome) {
    FILE *f = open_file_rw(EMPLOYEES_FILE);
    if (!f) return 0;
    Funcionario tmp;
    int found = 0;
    while (fread(&tmp, sizeof(Funcionario), 1, f) == 1) {
        if (strstr(tmp.nome, nome) != NULL) {
            printf("Codigo: %d\nNome: %s\nTelefone: %s\nCargo: %s\nSalario: %.2f\n-------------------\n",
                   tmp.codigo, tmp.nome, tmp.telefone, tmp.cargo, tmp.salario);
            found = 1;
        }
    }
    fclose(f);
    return found;
}

// Busca quarto por número
int buscar_quarto_por_numero(int numero, Quarto *out, long *pos_out) {
    FILE *f = open_file_rw(ROOMS_FILE);
    if (!f) return 0;
    Quarto tmp;
    long pos = 0;
    // varre os quartos e guarda também o índice (posição/registro) no arquivo
    // pos é o índice do registro, útil para sobrescrever diretamente o registro
    while (fread(&tmp, sizeof(Quarto), 1, f) == 1) {
        if (tmp.numero == numero) {
            if (out) *out = tmp;
            if (pos_out) *pos_out = pos;
            fclose(f);
            return 1;
        }
        pos++;
    }
    fclose(f);
    return 0;
}

// Atualiza um registro de quarto na posição pos (index) do arquivo
int atualizar_quarto_na_pos(long index, Quarto *q) {
    FILE *f = open_file_rw(ROOMS_FILE);
    if (!f) return 0;
    if (fseek(f, index * sizeof(Quarto), SEEK_SET) != 0) { fclose(f); return 0; }
    fwrite(q, sizeof(Quarto), 1, f);
    fclose(f);
    return 1;
}

// ---------- Funções de conversão/parse de datas ----------

// Converte string dd/mm/aaaa para time_t com hora definida (hour, minute)
// Retorna 1 se OK e preenche out, caso contrário 0
int parse_data_hora(const char *str, int hour, int minute, time_t *out) {
    int d, m, y;
    if (sscanf(str, "%d/%d/%d", &d, &m, &y) != 3) return 0;
    struct tm tm_ = {0};
    tm_.tm_mday = d;
    tm_.tm_mon = m - 1;
    tm_.tm_year = y - 1900;
    tm_.tm_hour = hour;
    tm_.tm_min = minute;
    tm_.tm_sec = 0;
    tm_.tm_isdst = -1;
    time_t t = mktime(&tm_);
    if (t == (time_t)-1) return 0;
    *out = t;
    return 1;
}

// Calcula diferença em dias (número de diárias) entre entrada e saída
int calcular_diarias(time_t entrada, time_t saida) {
    double diff = difftime(saida, entrada);
    int dias = (int)(diff / 86400.0 + 0.5); // arredonda
    if (dias < 0) dias = 0;
    return dias;
}

// Verifica se dois intervalos [a1,a2) e [b1,b2) se sobrepõem
int intervalo_sobrepoe(time_t a1, time_t a2, time_t b1, time_t b2) {
    return (a1 < b2) && (b1 < a2);
}

// ---------- Funções de cadastro (API pública) ----------

void cadastrar_cliente() {
    Cliente c;
    // gera código automaticamente
    c.codigo = next_client_code();
    printf("Cadastrando cliente - codigo gerado: %d\n", c.codigo);
    // leitura de campos do cliente (nome, endereco, telefone)
    printf("Nome: ");
    getchar(); // limpa newline remanescente do scanf anterior
    fgets(c.nome, NAME_LEN, stdin);
    c.nome[strcspn(c.nome, "\n")] = '\0';
    printf("Endereco: ");
    fgets(c.endereco, ADDR_LEN, stdin);
    c.endereco[strcspn(c.endereco, "\n")] = '\0';
    printf("Telefone: ");
    fgets(c.telefone, PHONE_LEN, stdin);
    c.telefone[strcspn(c.telefone, "\n")] = '\0';

    // grava o novo registro no final do arquivo de clientes
    FILE *f = open_file_rw(CLIENTS_FILE);
    if (!f) { perror("Erro ao abrir arquivo de clientes"); return; }
    fseek(f, 0, SEEK_END);
    fwrite(&c, sizeof(Cliente), 1, f);
    fclose(f);
    printf("Cliente cadastrado com sucesso.\n");
}

void cadastrar_funcionario() {
    Funcionario fnovo;
    fnovo.codigo = next_employee_code();
    printf("Cadastrando funcionario - codigo gerado: %d\n", fnovo.codigo);
    // lê os campos do funcionário e grava no arquivo
    printf("Nome: ");
    getchar();
    fgets(fnovo.nome, NAME_LEN, stdin);
    fnovo.nome[strcspn(fnovo.nome, "\n")] = '\0';
    printf("Telefone: ");
    fgets(fnovo.telefone, PHONE_LEN, stdin);
    fnovo.telefone[strcspn(fnovo.telefone, "\n")] = '\0';
    printf("Cargo: ");
    fgets(fnovo.cargo, ROLE_LEN, stdin);
    fnovo.cargo[strcspn(fnovo.cargo, "\n")] = '\0';
    printf("Salario: ");
    scanf("%lf", &fnovo.salario);

    FILE *f = open_file_rw(EMPLOYEES_FILE);
    if (!f) { perror("Erro ao abrir arquivo de funcionarios"); return; }
    fseek(f, 0, SEEK_END);
    fwrite(&fnovo, sizeof(Funcionario), 1, f);
    fclose(f);
    printf("Funcionario cadastrado com sucesso.\n");
}

void cadastrar_quarto() {
    Quarto q;
    printf("Numero do quarto (inteiro): ");
    scanf("%d", &q.numero);
    // verifica se já existe quarto com mesmo número
    Quarto tmp;
    if (buscar_quarto_por_numero(q.numero, &tmp, NULL)) {
        printf("Ja existe um quarto com esse numero.\n");
        return;
    }
    // ler capacidade e valor e gravar
    printf("Capacidade (numero de hospedes): ");
    scanf("%d", &q.capacidade);
    printf("Valor da diaria: ");
    scanf("%lf", &q.valor_diaria);
    q.status = 0; // desocupado ao cadastrar

    FILE *f = open_file_rw(ROOMS_FILE);
    if (!f) { perror("Erro ao abrir arquivo de quartos"); return; }
    fseek(f, 0, SEEK_END);
    fwrite(&q, sizeof(Quarto), 1, f);
    fclose(f);
    printf("Quarto cadastrado com sucesso.\n");
}

// Procura um quarto livre que suporte 'hospedes' e não tenha sobreposição de estadias
int encontrar_quarto_disponivel(int hospedes, time_t ent, time_t sai) {
    FILE *f = open_file_rw(ROOMS_FILE);
    if (!f) return -1;
    Quarto q;
    while (fread(&q, sizeof(Quarto), 1, f) == 1) {
        if (q.capacidade >= hospedes && q.status == 0) {
            // verificar se existe alguma estadia que sobreponha no período para este quarto
            FILE *fs = open_file_rw(STAYS_FILE);
            int sobrepoe = 0;
            if (fs) {
                Estadia e;
                while (fread(&e, sizeof(Estadia), 1, fs) == 1) {
                    if (e.quarto_numero == q.numero) {
                        // se existir uma estadia para este quarto que se sobrepõe
                        // ao intervalo solicitado, marcamos sobreposição
                        if (intervalo_sobrepoe(e.data_entrada, e.data_saida, ent, sai)) {
                            sobrepoe = 1; break;
                        }
                    }
                }
                fclose(fs);
            }
            if (!sobrepoe) {
                fclose(f);
                return q.numero;
            }
        }
    }
    fclose(f);
    return -1; // nenhum quarto encontrado
}

void cadastrar_estadia() {
    int cliente_codigo;
    int quantidade_hospedes;
    char entrada_s[32], saida_s[32];
    printf("Codigo do cliente: ");
    scanf("%d", &cliente_codigo);
    // verifica cliente existe
    Cliente ctmp;
    if (!buscar_cliente_por_codigo(cliente_codigo, &ctmp)) {
        printf("Cliente nao cadastrado. Cadastre o cliente antes de criar uma estadia.\n");
        return;
    }
    printf("Quantidade de hospedes: ");
    scanf("%d", &quantidade_hospedes);
    printf("Data de entrada (dd/mm/aaaa): ");
    scanf("%s", entrada_s);
    printf("Data de saida (dd/mm/aaaa): ");
    scanf("%s", saida_s);

    time_t ent, sai;
    if (!parse_data_hora(entrada_s, 14, 0, &ent)) { printf("Data de entrada invalida.\n"); return; }
    if (!parse_data_hora(saida_s, 12, 0, &sai)) { printf("Data de saida invalida.\n"); return; }
    if (difftime(sai, ent) <= 0) { printf("Data de saida deve ser posterior a data de entrada.\n"); return; }

    // encontra quarto disponivel
    int numero_quarto = encontrar_quarto_disponivel(quantidade_hospedes, ent, sai);
    if (numero_quarto == -1) {
        printf("Nenhum quarto disponivel para o periodo e capacidade solicitada.\n");
        return;
    }

    Estadia e;
    e.codigo = next_stay_code();
    e.cliente_codigo = cliente_codigo;
    e.quarto_numero = numero_quarto;
    e.data_entrada = ent;
    e.data_saida = sai;
    e.qtd_diarias = calcular_diarias(ent, sai);
    // valida diárias e marca a estadia como ativa
    if (e.qtd_diarias <= 0) { printf("Quantidade de diarias calculada invalida.\n"); return; }
    e.ativa = 1;

    // grava a estadia no arquivo de estadias (apêndice)
    FILE *f = open_file_rw(STAYS_FILE);
    if (!f) { perror("Erro ao abrir arquivo de estadias"); return; }
    fseek(f, 0, SEEK_END);
    fwrite(&e, sizeof(Estadia), 1, f);
    fclose(f);

    // atualiza o status do quarto para ocupado (procura posição e sobrescreve)
    Quarto qtmp; long pos;
    if (buscar_quarto_por_numero(numero_quarto, &qtmp, &pos)) {
        qtmp.status = 1; // ocupado
        atualizar_quarto_na_pos(pos, &qtmp);
    }

    printf("Estadia cadastrada com sucesso. Codigo da estadia: %d\n", e.codigo);
}

// Encontra estadia por código e retorna posição (index) no arquivo
int buscar_estadia_por_codigo(int codigo, Estadia *out, long *pos_out) {
    FILE *f = open_file_rw(STAYS_FILE);
    if (!f) return 0;
    Estadia e;
    long pos = 0;
    // varre o arquivo de estadias e devolve o registro e a posição (índice do registro)
    while (fread(&e, sizeof(Estadia), 1, f) == 1) {
        if (e.codigo == codigo) {
            if (out) *out = e;
            if (pos_out) *pos_out = pos;
            fclose(f);
            return 1;
        }
        pos++;
    }
    fclose(f);
    return 0;
}

// Atualiza estadia na posicao index
int atualizar_estadia_na_pos(long index, Estadia *e) {
    FILE *f = open_file_rw(STAYS_FILE);
    if (!f) return 0;
    if (fseek(f, index * sizeof(Estadia), SEEK_SET) != 0) { fclose(f); return 0; }
    fwrite(e, sizeof(Estadia), 1, f);
    fclose(f);
    return 1;
}

void dar_baixa_estadia() {
    int codigo;
    printf("Codigo da estadia para dar baixa: ");
    scanf("%d", &codigo);
    Estadia e;
    long pos;
    if (!buscar_estadia_por_codigo(codigo, &e, &pos)) {
        printf("Estadia nao encontrada.\n");
        return;
    }
    // busca info do quarto para pegar valor da diaria
    Quarto q;
    if (!buscar_quarto_por_numero(e.quarto_numero, &q, NULL)) {
        printf("Quarto da estadia nao encontrado (inconsistencia).\n");
        return;
    }

    // calcula total
    int diarias = e.qtd_diarias;
    double total = diarias * q.valor_diaria;
    printf("Resumo da estadia (codigo %d):\n", e.codigo);
    printf("Cliente codigo: %d\nQuarto: %d\nDiarias: %d\nValor da diaria: %.2f\nTotal a pagar: %.2f\n",
           e.cliente_codigo, e.quarto_numero, diarias, q.valor_diaria, total);

    // marcar quarto como desocupado
    Quarto qtmp; long posq;
    if (buscar_quarto_por_numero(e.quarto_numero, &qtmp, &posq)) {
        // atualiza o status do quarto para desocupado no arquivo
        qtmp.status = 0; // desocupado
        atualizar_quarto_na_pos(posq, &qtmp);
    }

    // marcar estadia como finalizada
    e.ativa = 0;
    atualizar_estadia_na_pos(pos, &e);

    printf("Checkout realizado e quarto marcado como desocupado.\n");
}

// Pesquisa clientes por nome ou codigo (interface simples)
void pesquisa_cliente_interface() {
    int opc;
    printf("Pesquisar por: 1) Codigo 2) Nome\n");
    scanf("%d", &opc);
    if (opc == 1) {
        int codigo; printf("Codigo: "); scanf("%d", &codigo);
        Cliente c; if (buscar_cliente_por_codigo(codigo, &c)) {
            printf("Codigo: %d\nNome: %s\nEndereco: %s\nTelefone: %s\n", c.codigo, c.nome, c.endereco, c.telefone);
        } else printf("Cliente nao encontrado.\n");
    } else if (opc == 2) {
        // leitura de nome parcial e busca por substring (caso-insensibilidade não implementada)
        char nome[NAME_LEN]; printf("Nome (substring): "); getchar(); fgets(nome, NAME_LEN, stdin); nome[strcspn(nome, "\n")] = '\0';
        if (!buscar_cliente_por_nome(nome)) printf("Nenhum cliente encontrado com esse nome.\n");
    } else printf("Opcao invalida.\n");
}

void pesquisa_funcionario_interface() {
    int opc;
    printf("Pesquisar por: 1) Codigo 2) Nome\n");
    scanf("%d", &opc);
    if (opc == 1) {
        int codigo; printf("Codigo: "); scanf("%d", &codigo);
        Funcionario f; if (buscar_funcionario_por_codigo(codigo, &f)) {
            printf("Codigo: %d\nNome: %s\nTelefone: %s\nCargo: %s\nSalario: %.2f\n", f.codigo, f.nome, f.telefone, f.cargo, f.salario);
        } else printf("Funcionario nao encontrado.\n");
    } else if (opc == 2) {
        char nome[NAME_LEN]; printf("Nome (substring): "); getchar(); fgets(nome, NAME_LEN, stdin); nome[strcspn(nome, "\n")] = '\0';
        if (!buscar_funcionario_por_nome(nome)) printf("Nenhum funcionario encontrado com esse nome.\n");
    } else printf("Opcao invalida.\n");
}

// Lista todas as estadias de um cliente (por codigo ou nome)
void listar_estadias_cliente() {
    int opc; printf("Pesquisar estadias por: 1) Codigo 2) Nome\n"); scanf("%d", &opc);
    int codigo = -1;
    if (opc == 1) {
        printf("Codigo do cliente: "); scanf("%d", &codigo);
        Cliente ctmp;
        if (!buscar_cliente_por_codigo(codigo, &ctmp)) { printf("Cliente nao encontrado.\n"); return; }
    } else if (opc == 2) {
        char nome[NAME_LEN]; printf("Nome (substring): "); getchar(); fgets(nome, NAME_LEN, stdin); nome[strcspn(nome, "\n")] = '\0';
        // se houver mais de um cliente com o mesmo nome parcial, listaremos estadias para todos
        FILE *f = open_file_rw(CLIENTS_FILE);
        if (!f) { printf("Erro ao abrir clientes.\n"); return; }
        Cliente ctmp; int any = 0;
        while (fread(&ctmp, sizeof(Cliente), 1, f) == 1) {
            if (strstr(ctmp.nome, nome) != NULL) {
                // listar estadias desse cliente
                FILE *fs = open_file_rw(STAYS_FILE);
                if (!fs) continue;
                Estadia e; int found = 0;
                while (fread(&e, sizeof(Estadia), 1, fs) == 1) {
                    if (e.cliente_codigo == ctmp.codigo) {
                        struct tm *t1 = localtime(&e.data_entrada);
                        struct tm *t2 = localtime(&e.data_saida);
                        char s1[32], s2[32];
                        strftime(s1, sizeof(s1), "%d/%m/%Y %H:%M", t1);
                        strftime(s2, sizeof(s2), "%d/%m/%Y %H:%M", t2);
                        printf("Estadia codigo: %d\nCliente: %s (codigo %d)\nQuarto: %d\nEntrada: %s\nSaida: %s\nDiarias: %d\nAtiva: %d\n----------------\n",
                               e.codigo, ctmp.nome, ctmp.codigo, e.quarto_numero, s1, s2, e.qtd_diarias, e.ativa);
                        found = 1; any = 1;
                    }
                }
                fclose(fs);
                if (!found) printf("Nenhuma estadia encontrada para o cliente codigo %d\n", ctmp.codigo);
            }
        }
        fclose(f);
        if (!any) printf("Nenhum cliente encontrado com esse nome ou sem estadias.\n");
        return;
    } else { printf("Opcao invalida.\n"); return; }

    // se veio por codigo
    FILE *fs = open_file_rw(STAYS_FILE);
    if (!fs) { printf("Erro ao abrir arquivo de estadias.\n"); return; }
    Estadia e; int found = 0;
    while (fread(&e, sizeof(Estadia), 1, fs) == 1) {
        if (e.cliente_codigo == codigo) {
            struct tm *t1 = localtime(&e.data_entrada);
            struct tm *t2 = localtime(&e.data_saida);
            char s1[32], s2[32];
            strftime(s1, sizeof(s1), "%d/%m/%Y %H:%M", t1);
            strftime(s2, sizeof(s2), "%d/%m/%Y %H:%M", t2);
            printf("Estadia codigo: %d\nQuarto: %d\nEntrada: %s\nSaida: %s\nDiarias: %d\nAtiva: %d\n----------------\n",
                   e.codigo, e.quarto_numero, s1, s2, e.qtd_diarias, e.ativa);
            found = 1;
        }
    }
    fclose(fs);
    if (!found) printf("Nenhuma estadia encontrada para esse cliente.\n");
}
