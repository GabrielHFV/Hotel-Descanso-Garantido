# Hotel Descanso Garantido - Sistema em C

Este projeto é um sistema simples em C para gerenciar clientes, funcionários, quartos e estadias
do hotel "Descanso Garantido". Os dados são armazenados em arquivos binários de acesso direto
(`clients.dat`, `employees.dat`, `rooms.dat`, `stays.dat`).

Como compilar (PowerShell / Windows):

```powershell
gcc "main.c" -o hotel.exe
```

Como executar:

```powershell
.\hotel.exe
```

Notas importantes:
- Ao cadastrar uma estadia o sistema exige que o cliente já exista e procura automaticamente
  um quarto disponível que suporte a quantidade de hóspedes.
- O horário considerado: entrada às 14:00 e saída às 12:00. As datas devem ser informadas
  no formato `dd/mm/aaaa`.
- O sistema gera automaticamente códigos para clientes, funcionários e estadias.

O código-fonte (`main.c`) contém comentários em português explicando cada bloco.

Se quiser que eu ajuste ou acrescente funcionalidades (por exemplo: listar todos os quartos,
editar registros, ou exportar relatórios), diga o que deseja e eu atualizo o código.
