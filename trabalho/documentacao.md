# Documentação do Trabalho — Sistema para Hotel "Descanso Garantido"

Autor: (seu nome aqui)

Data: 03/12/2025

Resumo
-------
Este documento descreve o sistema implementado para o Hotel "Descanso Garantido". O
objetivo do trabalho é substituir controles manuais (planilhas/cadernos) por um
pequeno sistema escrito em C que permita cadastrar clientes, funcionários, quartos e
estadias, garantindo as restrições pedidas (não duplicar códigos, não sobrepor
reservas, só reservar quartos desocupados, etc.).

O sistema armazena todos os dados em arquivos binários de acesso direto, com
registros de tamanho fixo para facilitar leitura e escrita por índice.

Conteúdo deste documento
- Visão geral do sistema
- Modelo de dados
- Regras e validações (restrições)
- Estrutura de arquivos e persistência
- Organização do código (arquivos fonte)
- Como compilar e executar
- Guia de uso (fluxo de operações e exemplos)
- Decisões de projeto e observações
- Limitações conhecidas e melhorias sugeridas
- Testes realizados

1. Visão geral do sistema
-------------------------
O sistema é um aplicativo console (linha de comando) escrito em C. Ele fornece um
menu textual com as opções:

- Cadastrar cliente
- Cadastrar funcionário
- Cadastrar quarto
- Cadastrar estadia (reservar)
- Dar baixa (checkout) em estadia — calcular o valor e liberar o quarto
- Pesquisar cliente (por código ou nome)
- Pesquisar funcionário (por código ou nome)
- Listar todas as estadias de um cliente (por código ou nome)

As operações realizam leitura e escrita em arquivos binários locais na mesma pasta
do executável:

- `clients.dat` — clientes
- `employees.dat` — funcionários
- `rooms.dat` — quartos
- `stays.dat` — estadias

2. Modelo de dados
-------------------
Os registros são estruturados com campos fixos (tamanhos estáticos) para simplificar
o uso dos arquivos binários.

- CLIENTE
	- `codigo` (int)
	- `nome` (string fixa)
	- `endereco` (string fixa)
	- `telefone` (string fixa)

- FUNCIONARIO
	- `codigo` (int)
	- `nome` (string fixa)
	- `telefone` (string fixa)
	- `cargo` (string fixa)
	- `salario` (double)

- QUARTO
	- `numero` (int) — chave única para o quarto
	- `capacidade` (int) — quantidade de hóspedes suportada
	- `valor_diaria` (double)
	- `status` (int) — 0 = desocupado, 1 = ocupado

- ESTADIA
	- `codigo` (int)
	- `data_entrada` (time_t) — instante com hora definida (entrada às 14:00)
	- `data_saida` (time_t) — instante com hora definida (saída às 12:00)
	- `qtd_diarias` (int)
	- `cliente_codigo` (int)
	- `quarto_numero` (int)
	- `ativa` (int) — 1 = ativa/pendente, 0 = finalizada

3. Regras e validações (restrições)
-----------------------------------
- Não existirão dois clientes com o mesmo `codigo`. O sistema gera códigos de
	forma automática (auto-incremento simples) com base no maior código existente.
- Não existirão dois funcionários com o mesmo `codigo`. Também é gerado automaticamente.
- Não existirão dois quartos com o mesmo `numero` (o sistema bloqueia o cadastro
	caso o número já exista).
- Para cadastrar uma estadia é necessário que o cliente já esteja cadastrado.
- As estadias só podem ser cadastradas para quartos com `status = desocupado`.
- Não pode haver mais de uma estadia para o mesmo quarto em um mesmo período —
	ou seja, as estadias não podem se sobrepor. A verificação considera os instantes
	(entrada, saída) (intervalo semi-aberto) e rejeita sobreposição parcial ou total.
- As diárias são calculadas como a diferença em dias entre `data_saida` e
	`data_entrada`. No sistema, a entrada possui hora 14:00 e a saída 12:00. O número
	de diárias é arredondado a partir da diferença em segundos por 86400.

4. Estrutura de arquivos e persistência
--------------------------------------
Cada entidade tem seu arquivo binário próprio. Os registros são gravados sequencialmente
no final do arquivo ao cadastrar uma nova entidade. Para operações que exigem
atualização de um registro (por exemplo, marcar quarto ocupadoo/desocupado ou
finalizar uma estadia), o sistema busca a posição do registro (índice) e sobreescreve
o registro na posição correta usando `fseek` e `fwrite`.

Vantagens dessa abordagem:
- Simplicidade de implementação.
- Acesso direto por posição para atualizações.

Desvantagens:
- Não há compactação automática: se muitos registros forem removidos (não é
	implementado no sistema), o arquivo pode ficar fragmentado.

5. Organização do código
------------------------
Os principais arquivos do projeto são:

- `main.c` — contém o menu principal e chama as funções implementadas em `hotel.c`.
	O `main` é propositalmente simples para separar interface e lógica.
- `hotel.h` — arquivo de cabeçalho com os protótipos públicos das funções.
- `hotel.c` — implementação das funções de negócio: cadastro, buscas, reservas,
	checkout e manipulação dos arquivos binários. Contém comentários explicativos
	espalhados em blocos para facilitar a leitura.
- `README.md` — instruções curtas de compilação e execução.
- `documentacao.md` — este documento detalhado.

Mapeamento de funções importantes (em `hotel.c`):

- `cadastrar_cliente()` — lê dados do usuário, gera código automático e grava em `clients.dat`.
- `cadastrar_funcionario()` — mesma lógica para `employees.dat`.
- `cadastrar_quarto()` — valida número único e grava em `rooms.dat`.
- `cadastrar_estadia()` — valida existência do cliente, encontra quarto disponível
	que suporte a capacidade e não possua sobreposição de estadias; grava em `stays.dat`
	e marca o quarto como ocupado.
- `dar_baixa_estadia()` — localiza a estadia, calcula o total a pagar (diárias × valor),
	marca o quarto como desocupado e finaliza a estadia no arquivo.
- `pesquisa_cliente_interface()` / `pesquisa_funcionario_interface()` — interfaces
	para pesquisar por código ou por nome (substring).
- `listar_estadias_cliente()` — lista todas as estadias associadas a um cliente
	(procura por código ou por nome parcial e imprime as estadias encontradas).

6. Como compilar e executar
---------------------------
Pré-requisitos:
- GCC (MinGW) ou outro compilador C compatível no Windows. O projeto foi testado
	com `gcc` (MinGW) via PowerShell.

Comandos (PowerShell) a partir da pasta do projeto:

```powershell
gcc "main.c" "hotel.c" -o "hotel.exe"
.\hotel.exe
```

Para recompilar após alterações, execute novamente o comando `gcc`.

7. Guia de uso e exemplo de execução
-----------------------------------
Ao executar `hotel.exe` o sistema mostra o menu com opções numeradas. Abaixo há
um exemplo passo-a-passo (entradas fornecidas pelo usuário) que representa um
fluxo típico: cadastrar cliente → cadastrar quarto → cadastrar estadia → checkout.

Exemplo (entrada do usuário indicada entre colchetes):

1) Cadastrar cliente

- Escolha opção `1` no menu.
- Nome: [João Silva]
- Endereço: [Rua A, 123]
- Telefone: [(71) 99999-9999]

Resultado: cliente é cadastrado com `codigo` gerado automaticamente (ex.: 1).

2) Cadastrar quarto

- Escolha opção `3` no menu.
- Número do quarto: [101]
- Capacidade: [2]
- Valor da diária: [150.00]

Resultado: quarto 101 cadastrado e definido como desocupado.

3) Cadastrar estadia

- Escolha opção `4` no menu.
- Código do cliente: [1]
- Quantidade de hóspedes: [2]
- Data de entrada: [15/12/2025]
- Data de saída: [17/12/2025]

Processo interno:
- O sistema converte as datas: entrada → 15/12/2025 14:00, saída → 17/12/2025 12:00.
- Calcula `qtd_diarias` = 2.
- Procura um quarto livre que suporte 2 hóspedes e não possua sobreposição de estadias.
- Se encontrado (ex.: quarto 101), grava a estadia em `stays.dat` e marca o quarto
	como `ocupado` no `rooms.dat`.

4) Dar baixa (checkout)

- Escolha opção `5` no menu.
- Código da estadia: [1]

O sistema localiza a estadia, recupera o valor da diária do quarto (ex.: 150.00),
calcula o total (2 × 150.00 = 300.00), imprime o resumo e marca a estadia como
finalizada (`ativa = 0`) e o quarto como `desocupado`.

Observações de uso
- Ao pesquisar por nome, a busca é por substring (case-sensitive). Ou seja, ao
	pesquisar por `João` irá corresponder a `João Silva`.
- Ao informar datas, use o formato `dd/mm/aaaa`. O sistema valida as datas e
	exige que a data de saída seja posterior à data de entrada.
- Se quiser reiniciar os arquivos (limpar dados de teste), remova os arquivos
	`clients.dat`, `employees.dat`, `rooms.dat` e `stays.dat` na pasta do projeto
	antes de executar (PowerShell):

```powershell
Remove-Item clients.dat, employees.dat, rooms.dat, stays.dat -ErrorAction SilentlyContinue
```

8. Decisões de projeto e observações técnicas
--------------------------------------------
- Escolha de arquivos binários com registros fixos:
	- Simplifica leitura/escrita e permite sobrescrever registros por índice.
	- Evita a complexidade de um banco de dados ou de arquivos de texto que
		exigiriam parsing mais complexo.
	- É adequado para um trabalho acadêmico com volume de dados pequeno.

- Auto-incremento de códigos:
	- Implementado lendo-se o arquivo e determinando o maior código existente.
	- É simples, porém tem custo linear na hora de gerar o próximo código se o
		arquivo for grande. Para este trabalho isso é aceitável.

- Verificação de sobreposição de estadias:
	- Usa-se a lógica de intervalos: dois intervalos (a1,a2) e (b1,b2) sobrepõem
		se (a1 < b2) && (b1 < a2).
	- As horas fixas (14:00 entrada, 12:00 saída) reduzem ambiguidades no cálculo.

9. Limitações conhecidas e melhorias sugeridas
----------------------------------------------
- A busca por nome é simples (substring e case-sensitive). Melhorar para
	case-insensitive ou usar normalização de acentos seria útil.
- Não há função para editar ou remover registros individuais (clientes,
	funcionários, quartos, estadias). Implementar edição/remoção exigiria
	cuidado com consistência (por exemplo, não permitir remover cliente com estadias
	ativas).
- O auto-incremento lê todo o arquivo para descobrir o próximo código. Uma
	alternativa é manter um arquivo separado de metadados com o último código usado.
- Não há controle de concorrência (não aplicável a um programa de console),
	mas impedir múltiplos processos alterando os arquivos simultaneamente não é
	tratado.
- O cálculo de diárias é aproximado: usa diferença em dias por segundos e
	arredonda. Em cenários reais, regras comerciais de cobrança podem ser mais
	complexas (meio-dia/horas extras, políticas de early-checkin/late-checkout).

10. Testes realizados
---------------------
Foram realizados testes manuais com os seguintes fluxos:

- Cadastro de vários clientes e verificação de geração de códigos distintos.
- Cadastro de quartos com diferentes capacidades e valores.
- Reserva de estadias com datas que não se sobrepõem — confirmação de que
	o mesmo quarto não é atribuído para períodos sobrepostos.
- Tentativa de reservar com cliente inexistente — o sistema rejeita corretamente.
- Checkout de estadia — cálculo do total e liberação do quarto.


Fim da documentação.

