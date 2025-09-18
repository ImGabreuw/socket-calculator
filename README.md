# Socket Calculator

Um sistema cliente-servidor para realizar operações matemáticas básicas via sockets TCP.

## Integrantes

- Gabriel Ken Kazama Geronazzo - 10418247
- Lucas Pires de Camargo Sarai - 10418013

## Como Compilar e Executar

### Compilação

Use o Makefile fornecido para compilar o projeto:

```bash
# Compilar ambos (servidor e cliente)
make

# Ou compilar individualmente
make server
make client

# Limpar arquivos compilados
make clean
```

### Execução

1. **Iniciar o servidor:**

```bash
./server
# ou
make run-server
```

2. **Conectar cliente(s):**

```bash
./client
# ou
make run-client
```

O servidor, por padrão, aceita até 5 clientes simultâneos na porta 9002.

## Formato do Protocolo

### Comandos Suportados

| Comando       | Formato         | Exemplo    | Resposta       |
| ------------- | --------------- | ---------- | -------------- |
| Adição        | `ADD NUM1 NUM2` | `ADD 10 5` | `OK 15.000000` |
| Subtração     | `SUB NUM1 NUM2` | `SUB 10 5` | `OK 5.000000`  |
| Multiplicação | `MUL NUM1 NUM2` | `MUL 10 5` | `OK 50.000000` |
| Divisão       | `DIV NUM1 NUM2` | `DIV 10 5` | `OK 2.000000`  |
| Sair          | `QUIT`          | `QUIT`     | `Goodbye!`     |

### Mensagens de Erro

- **Formato inválido:** `ERR EINV Invalid command format. Use: OPERATION NUMBER1 NUMBER2`
- **Operação desconhecida:** `ERR EINV Unknown operation. Use ADD, SUB, MUL, DIV or 'quit' to disconnect.`
- **Divisão por zero:** `ERR EZDV Division by zero is not allowed.`
- **Servidor lotado:** `ERR ESRV Server is full. Maximum number of users reached. Try again later.`

### Exemplos

```
Cliente conecta:
> Connected to chat server!
> Welcome! Type the expression to evaluate or 'QUIT' to disconnect.

Operações:
ADD 15 25
> OK 40.000000

DIV 100 0
> ERR EZDV Division by zero is not allowed.

INVALID 1 2
> ERR EINV Unknown operation. Use ADD, SUB, MUL, DIV or 'quit' to disconnect.

QUIT
> Goodbye!
> Disconnected from server.
```

## Decisões de Projeto

### Arquitetura

- **Modelo:** Cliente-servidor com threads
- **Comunicação:** Sockets TCP (IPv4)
- **Concorrência:** Uma thread por cliente no servidor
- **Sincronização:** Mutex para proteger lista de clientes conectados

### Gerenciamento de Threads

- **Servidor:** Usa `pthread_detach()` para threads de cliente, permitindo limpeza automática de recursos sem necessidade de `pthread_join()`

- **Cliente:** Usa `pthread_join()` para sincronizar thread de recebimento de mensagens do servidor com a thread principal antes de encerrar

- **Justificativa:** No servidor, não precisamos esperar threads individuais terminarem (detach é mais apropriado). No cliente, queremos garantir que a thread de recebimento de mensagens termine antes de fechar o socket (join é necessário)

### Estruturas de Dados

- **Lista ligada simples** para manter clientes conectados
- **Mutex global** para proteger operações na lista de clientes
- **Struct ClientData** para passar dados para threads de forma segura e estruturada

### Protocolo de Comunicação

- **Comandos em maiúsculas** para consistência
- **Números em ponto flutuante** (double) para suportar decimais
- **Mensagens de erro padronizadas** com códigos (EINV, EZDV, ESRV)
- **Respostas prefixadas** com "OK" ou "ERR" para facilitar parsing

## Limitações

### Funcionalidades

1. **Operações limitadas:** Apenas +, -, \*, / (sem potenciação, raiz, etc.)
2. **Sem histórico:** Não mantém registro de operações anteriores
3. **Números apenas:** Não suporta operações com variáveis ou expressões complexas

### Técnicas

1. **Máximo 5 clientes simultâneos:** Definido por `MAX_USERS_CONNECTED`
2. **Buffer fixo:** Mensagens limitadas a 1024 bytes (`MAX_MESSAGE_SIZE`)
3. **Sem reconexão automática:** Cliente deve reconectar manualmente se conexão for perdida
4. **Porta fixa:** Servidor sempre usa porta 9002
5. **IPv4 apenas:** Não suporta IPv6
6. **Localhost apenas:** Cliente conecta apenas em 127.0.0.1
