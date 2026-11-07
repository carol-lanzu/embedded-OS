# Plano dos Blocos C e D, explicado de forma simples

Este documento explica **o que precisa ser feito** nos Blocos C e D do trabalho T1, **por que**, **em quais arquivos**, e **como conferir** se deu certo. A ideia é que dê para entender sem conhecer os termos da área. Quando aparecer uma palavra técnica, ela vem explicada logo em seguida (e também no glossário no final).

---

## 1. Primeiro: o que é esse projeto?

O projeto `AdidOS.X` é um **sistema operacional bem pequeno**, feito em aula, para rodar num microcontrolador (um "mini computador" num único chip, o PIC24). Ele é chamado de **RTOS** (sistema operacional de tempo real).

Pense nele como um **gerente de uma cozinha com um único fogão**:

- Existem várias **tarefas** (como cozinheiros), mas só **uma** pode usar o fogão (o processador) por vez.
- O gerente decide **quem usa o fogão agora**. Essa parte do sistema se chama **escalonador**.
- A cada poucos milissegundos (cerca de 4 ms), um "relógio" interrompe e o gerente decide de novo quem vai cozinhar. Isso dá a impressão de que todos trabalham ao mesmo tempo.
- Cada tarefa tem um **estado**:
  - **pronta** (esperando a vez de usar o fogão),
  - **executando** (usando o fogão agora),
  - **esperando um tempo** (tipo "volto em 5 minutos"),
  - **bloqueada** (parada esperando alguma coisa ficar disponível).
- Cada tarefa tem uma **prioridade** (um número que diz o quanto ela é importante).
- Existe sempre uma tarefa chamada **idle** ("ociosa"), que só roda quando ninguém mais quer o fogão.

O sistema já sabe fazer várias coisas: trocar de tarefa, contar tempo, **semáforos** (um jeito de tarefas se avisarem e esperarem umas pelas outras), **fila de mensagens** (tarefas mandando recados umas para as outras), comunicação serial (UART) e PWM.

### Onde fica cada coisa (só o que importa para C e D)

| Arquivo | O que tem lá |
|---|---|
| `types.h` | A "ficha" de cada tarefa (`tcb_t`) e o formato das estruturas (semáforo, mutex, etc.) |
| `kernel.c` | Criação das tarefas (`create_task`) e a lista com todas elas (`ReadyQueue`) |
| `sync.c` | Semáforos (já prontos) e mutex (**vazio, é o Bloco C**) |
| `mem.c` | O gerenciador de memória (`os_malloc` para pegar memória, `os_free` para devolver) |
| `os_config.h` | As "chaves de configuração" do sistema (quantas tarefas, tamanho da memória, etc.) |
| `user_app.c` e `main.c` | As tarefas de exemplo (é onde montamos os testes) |

---

## 2. O que o Bloco C pede: Mutex e Herança de Prioridade

### 2.1 O que é um mutex?

Um **mutex** é como a **chave do único banheiro** de um lugar:

- Quem quer usar o banheiro **pega a chave** (isso se chama **lock**, "trancar").
- Se a chave já está com alguém, a pessoa **fica esperando na fila**, parada (a tarefa fica **bloqueada**).
- Quem termina **devolve a chave** (isso se chama **unlock**, "destrancar"). Se tem gente na fila, a chave vai direto para **a primeira pessoa da fila**.

Serve para que duas tarefas **nunca mexam na mesma coisa ao mesmo tempo** (por exemplo, duas tarefas escrevendo na serial ao mesmo tempo e embaralhando as frases).

> Diferença para o semáforo, que já existe: o semáforo é um "contador de vagas" e qualquer um pode liberar. O mutex tem **dono**: só quem pegou a chave pode devolver. E é justamente por ter dono que dá para fazer a herança de prioridade.

### 2.2 O problema que a herança de prioridade resolve

Imagine três tarefas:

- **Baixa** (prioridade 1): está com a chave do banheiro.
- **Média** (prioridade 2): não quer o banheiro, só quer ficar trabalhando muito tempo.
- **Alta** (prioridade 3): precisa do banheiro **urgentemente**.

O que acontece **sem** herança:

1. A Baixa pega a chave.
2. A Alta chega, quer a chave, e fica esperando a Baixa terminar.
3. A Média, que é mais importante que a Baixa, passa na frente da Baixa e ocupa o processador por muito tempo.
4. A Baixa não consegue terminar e devolver a chave, e a **Alta (a mais importante de todas) fica presa por causa da Média**.

Isso se chama **inversão de prioridade**: a menos importante acaba atrasando a mais importante.

A **solução (herança de prioridade)**: enquanto a Alta estiver esperando a chave que está com a Baixa, a Baixa **"herda" temporariamente a prioridade da Alta** (passa a valer 3). Assim a Média não consegue passar na frente, a Baixa termina rápido, devolve a chave, e **volta a ser prioridade 1**.

### 2.3 O que precisa ser feito no Bloco C

1. Dar ao mutex os "campos" que ele precisa: se está trancado ou não, quem é o dono, e a fila de quem espera.
2. Guardar na ficha de cada tarefa qual era a **prioridade original** dela, para conseguir voltar ao normal depois.
3. Escrever as três funções do mutex: **iniciar**, **trancar** e **destrancar**.
4. Montar um teste com as tarefas Baixa, Média e Alta para mostrar a herança funcionando.

---

## 3. O que o Bloco D pede: Alocação Dinâmica

### 3.1 Memória fixa x memória "sob demanda"

Hoje o sistema reserva toda a memória **de antemão, com tamanho fixo**. Isso se chama alocação **estática**. É como um restaurante que deixa **mesas reservadas para 6 grupos** mesmo que só venham 3: o espaço das outras 3 fica parado, sem uso.

**Alocação dinâmica** é pegar memória **só na hora que precisa**, de um "estoque" comum. Esse estoque se chama **heap**. Para pegar um pedaço usa-se `os_malloc`; para devolver, `os_free`. Essas duas funções já existem no projeto (em `mem.c`), e o trabalho exige usar **só elas**.

### 3.2 O que vamos tornar dinâmico: a pilha de cada tarefa

Cada tarefa tem uma **pilha**: um "caderno de rascunho" particular onde ela anota suas contas e onde o sistema guarda "onde ela parou" quando sai do processador. Hoje cada tarefa tem um caderno de tamanho fixo **já reservado**, mesmo para tarefas que nunca foram criadas.

A proposta é: **quando uma tarefa for criada, ela pede o caderno ao estoque (`os_malloc`)**. Se o estoque acabar, a tarefa simplesmente não é criada (e o sistema continua funcionando com as outras).

O planejamento sugeria duas opções: a pilha da tarefa ou o espaço da fila de mensagens. Escolhi a **pilha** porque ela é a maior estrutura do sistema, é claramente uma parte interna dele (a pessoa que usa o sistema nunca mexe nela diretamente) e é a mais fácil de explicar na apresentação.

### 3.3 Dois cuidados importantes

- **Endereço par:** o processador PIC24 lê a memória em pedaços de 2 bytes e **trava (reinicia sozinho)** se tentar ler um pedaço de 2 bytes começando num endereço ímpar. O estoque de memória (`heap_mem`) hoje não garante que começa num endereço par. Basta uma linha para garantir isso.
- **Tamanho do estoque:** cada caderno ocupa 256 bytes, mais 4 bytes de "etiqueta" que o gerenciador de memória coloca antes de cada pedaço. O trabalho final precisa de pelo menos 5 tarefas (4 da aplicação + a idle), ou seja, cerca de 1300 bytes. O estoque hoje tem 1024, então vamos aumentar para 2048. Cabe tranquilo, porque a memória que deixa de ficar reservada nas fichas das tarefas é ainda maior.

---

## 4. Decisões que precisam do seu "ok"

Estes pontos não estão definidos no planejamento. Abaixo está o que eu proponho; se preferir outra coisa, é só avisar.

1. **Número maior = mais importante?** Proponho que sim (prioridade 3 é mais importante que 1). O código atual já vai nessa linha (a idle tem 4 e as tarefas têm 5). Isso também é uma decisão do Bloco B, então vale combinar com quem fizer o Bloco B.
2. **Quem pega a chave quando ela é devolvida?** Proponho **o primeiro da fila** (ordem de chegada), como diz o planejamento.
3. **A chave vai direto para o próximo da fila**, sem ficar "solta" nem por um instante. Assim nenhuma outra tarefa consegue "furar a fila".
4. **Estrutura dinâmica do Bloco D:** a pilha das tarefas (explicado na seção 3.2).

### Coisas que dependem de outros blocos

- O **teste** da herança de prioridade só funciona depois que o **Bloco B** (escalonador por prioridade) estiver pronto. Antes disso o sistema dá a vez para todo mundo igualmente, e a prioridade não muda nada na prática. O **código** do Bloco C pode ser escrito antes, sem problema.
- O Bloco D precisa da chave `DYNAMIC_ALLOCATION` ligada (passo do Bloco A). Se o Bloco A ainda não tiver feito isso, ligamos no Bloco D.

### Limitações que vamos aceitar (para manter simples)

- Se uma tarefa segurar **duas chaves ao mesmo tempo**, a volta para a prioridade original pode acontecer cedo demais. O trabalho não pede esse caso.
- Se uma tarefa tentar pegar **de novo** uma chave que já está com ela, ela fica travada. Também fora do escopo.

---

## 5. Passo a passo

Os passos estão na ordem em que devem ser feitos.

### Bloco C: Mutex e Herança de Prioridade

**Passo C1: Guardar a prioridade original na ficha da tarefa**
- **Arquivo:** `types.h`
- **O que fazer:** na ficha da tarefa (`tcb_t`), adicionar um campo novo chamado `task_base_prior`, logo abaixo de `task_prior`.
- **Por quê:** a prioridade atual pode subir temporariamente (herança). A original precisa ficar guardada em algum lugar para depois voltar ao normal.

**Passo C2: Preencher esse campo quando a tarefa nasce**
- **Arquivo:** `kernel.c`, função `create_task`
- **O que fazer:** quando a tarefa é criada, a prioridade original recebe o mesmo valor da prioridade passada.
- **Depende de:** C1.

**Passo C3: Definir como é um mutex**
- **Arquivo:** `types.h`, estrutura `mutex_t` (hoje vazia)
- **O que fazer:** colocar dentro dela:
  - se está trancado ou não;
  - quem é o dono (a posição da tarefa na lista de tarefas);
  - a fila de espera (do mesmo jeito que o semáforo já faz);
  - quantas tarefas estão na fila.

**Passo C4: Função de iniciar o mutex (`mutex_init`)**
- **Arquivo:** `sync.c`
- **O que fazer:** deixar tudo zerado (destrancado e fila vazia).

**Passo C5: Função de trancar (`mutex_lock`)**
- **Arquivo:** `sync.c`
- **O que fazer, em palavras:**
  1. "Pausar" o relógio do sistema, para ninguém interromper no meio (o semáforo já faz isso).
  2. Se a chave está **livre**: pega a chave e vira o dono.
  3. Se a chave está **com alguém**:
     - se quem chegou é **mais importante** que o dono, o dono **sobe** para a prioridade de quem chegou (herança);
     - quem chegou entra na fila, fica **bloqueado** e cede o processador.
  4. "Despausar" o relógio.
- **Depende de:** C1, C3 e a decisão 1.

**Passo C6: Função de destrancar (`mutex_unlock`)**
- **Arquivo:** `sync.c`
- **O que fazer, em palavras:**
  1. "Pausar" o relógio.
  2. Se quem está chamando **não é o dono**, não faz nada.
  3. O dono **volta para a prioridade original**.
  4. Se tem gente na fila: o primeiro da fila vira o novo dono e fica pronto para rodar, e o sistema reavalia quem deve usar o processador agora.
  5. Se a fila está vazia: o mutex fica destrancado.
  6. "Despausar" o relógio.
- **Depende de:** C2 e C5.

**Passo C7: Montar a demonstração**
- **Arquivos:** `user_app.c` e `main.c`
- **O que fazer:** criar as três tarefas da história (Baixa, Média e Alta), cada uma piscando um LED diferente (RE0, RE1 e RE2), e um mutex compartilhado. Se quiser, também mostrar mensagens na serial ("Baixa pegou a chave", "Alta pegou a chave", etc.).
- **Depende de:** Bloco B pronto.

### Bloco D: Pilha das tarefas no "estoque" de memória

**Passo D1: Ligar a alocação dinâmica e aumentar o estoque**
- **Arquivo:** `os_config.h`
- **O que fazer:** `DYNAMIC_ALLOCATION` passa para `ON` (se o Bloco A ainda não tiver ligado) e `HEAP_SIZE` passa para `2048`.

**Passo D2: Garantir que o estoque começa num endereço par**
- **Arquivo:** `mem.c`
- **O que fazer:** adicionar um "atributo de alinhamento" na declaração de `heap_mem` (uma linha). Explicação na seção 3.3.

**Passo D3: A ficha da tarefa passa a ter só um "endereço do caderno"**
- **Arquivo:** `types.h`
- **O que fazer:** quando a alocação dinâmica estiver ligada, a ficha guarda só **onde está** o caderno (um ponteiro), em vez do caderno inteiro. Com ela desligada, continua como hoje. Assim a chave de configuração funciona nos dois sentidos.

**Passo D4: Preparar o estoque antes de qualquer pedido**
- **Arquivo:** `kernel.c`, função `os_config`
- **O que fazer:** mover a preparação do estoque (`os_heap_init`) para o começo da função, para garantir que ela acontece antes de qualquer tarefa pedir memória.

**Passo D5: A tarefa pede o caderno ao nascer**
- **Arquivo:** `kernel.c`, função `create_task`
- **O que fazer:** antes de montar a tarefa, pedir 256 bytes ao `os_malloc`. Se o estoque acabou (resposta vazia), a tarefa não é criada e a função termina ali.
- **Depende de:** D3 e D4.

**Passo D6: Conferir**
- Rodar os testes D-1 a D-6 da seção 6.

### Ordem geral

C1 → C2 → C3 → C4 → C5 → C6 → (esperar o Bloco B) → C7

D1 → D2 → D3 → D4 → D5 → D6

Os Blocos C e D não dependem um do outro. Dá para fazer um inteiro e depois o outro.

---

## 6. Como conferir se deu certo (testes)

### Ferramentas

- **MPLAB X, modo simulador:**
  - **janela "Watch"**: mostra o valor das variáveis enquanto o programa roda;
  - **"breakpoint"**: um ponto de parada, onde o programa congela para você olhar os valores.
- **Proteus:** ver os LEDs piscando e as mensagens no terminal serial.

### Testes do Bloco C

| Nº | O que testa | Como fazer | O que deve acontecer |
|---|---|---|---|
| C-1 | A prioridade original é guardada | Criar tarefas e olhar as fichas na janela Watch | Em toda tarefa, a prioridade original é igual à prioridade usada na criação |
| C-2 | Iniciar o mutex | Breakpoint logo depois de `mutex_init` | Mutex destrancado e fila vazia |
| C-3 | Pegar a chave livre | Uma tarefa chama `mutex_lock` com o mutex livre | Ela vira a dona, o mutex fica trancado e a tarefa continua rodando normalmente |
| C-4 | Esperar quando a chave está ocupada | Uma 2ª tarefa tenta pegar a chave enquanto a 1ª segura | A 2ª fica **bloqueada**, aparece na fila e o LED dela **para de piscar** até a chave ser devolvida |
| C-5 | Devolver a chave sem fila | `mutex_unlock` sem ninguém esperando | O mutex fica destrancado |
| C-6 | Ordem da fila | Duas tarefas (A e depois B) esperando a chave | Na 1ª devolução a dona vira A; na 2ª, vira B |
| C-7 | Ninguém mexe junto | Duas tarefas escrevem frases na serial, cada uma com a chave na mão | As frases nunca saem misturadas no terminal |
| C-8 | Herança: a prioridade sobe | Baixa (1) segura a chave e Alta (3) tenta pegar | A prioridade atual da Baixa passa a ser **3**; a original continua **1** |
| C-9 | Não sobe sem motivo | Uma tarefa menos ou igualmente importante espera a chave | A prioridade do dono **não muda** |
| C-10 | Herança: a prioridade volta | Baixa devolve a chave | A prioridade atual da Baixa volta para **1** |
| C-11 | A história completa (precisa do Bloco B) | Rodar a demonstração do passo C7 | Enquanto a Alta espera, a **Média não roda**. Ordem: Alta bloqueia → Baixa termina → Baixa devolve → Alta roda. Para comparar, desligar a linha da herança: aí a Média passa a atrasar a Alta |
| C-12 | Nada quebrou | Rodar as tarefas antigas que usam semáforo e fila de mensagens | Continuam funcionando como antes |

### Testes do Bloco D

| Nº | O que testa | Como fazer | O que deve acontecer |
|---|---|---|---|
| D-1 | Compila nos dois modos | Compilar com `DYNAMIC_ALLOCATION` em `ON` e depois em `OFF` | Compila sem erro nos dois |
| D-2 | A memória fixa diminuiu | Comparar o uso de memória no "Dashboard" do MPLAB X com `ON` e com `OFF` | Com `ON`, a lista de tarefas ocupa bem menos (cerca de 256 bytes a menos por tarefa) e aparece o estoque de 2048 bytes |
| D-3 | O caderno veio do estoque | Olhar na janela Watch o endereço do caderno de cada tarefa | Todos ficam **dentro** do `heap_mem`, em endereço **par**, um a 260 bytes do outro |
| D-4 | As "etiquetas" do estoque estão certas | Olhar os 4 bytes antes de cada caderno | Tamanho = 256 e marcado como "em uso" |
| D-5 | Nada se corrompe | Rodar pelo menos 30 segundos com 4 tarefas + idle | O sistema não reinicia sozinho, os LEDs continuam piscando e contadores dentro das tarefas sempre aumentam (nunca voltam ou pulam valores). As etiquetas do teste D-4 continuam iguais |
| D-6 | O estoque acaba | Diminuir o `HEAP_SIZE` e tentar criar mais tarefas do que cabe | A tarefa que não coube **não é criada**, e as outras continuam rodando normalmente |

---

## 7. Glossário rápido

| Termo | Significado simples |
|---|---|
| **RTOS** | Sistema operacional pequeno, feito para controlar tarefas com horários previsíveis |
| **Microcontrolador (PIC24)** | Um computador inteiro dentro de um único chip |
| **Tarefa** | Um pedaço do programa que roda "em paralelo" com os outros (cada cozinheiro) |
| **Escalonador** | A parte do sistema que decide qual tarefa usa o processador agora |
| **Prioridade** | Número que diz o quanto uma tarefa é importante |
| **Round-Robin** | Revezamento: tarefas de mesma importância se alternam em turnos |
| **Bloqueada** | Tarefa parada esperando algo (por exemplo, uma chave) |
| **Idle** | Tarefa "de enchimento" que roda quando ninguém mais quer o processador |
| **Semáforo** | Contador de vagas: as tarefas esperam quando não há vaga |
| **Mutex** | Chave única de um recurso; só quem pegou pode devolver |
| **Lock / Unlock** | Pegar a chave / devolver a chave |
| **Inversão de prioridade** | Quando uma tarefa pouco importante acaba atrasando uma muito importante |
| **Herança de prioridade** | O dono da chave "pega emprestada" a importância de quem está esperando, até devolver a chave |
| **Alocação estática** | Memória reservada desde o início, com tamanho fixo |
| **Alocação dinâmica** | Memória pedida na hora que precisa |
| **Heap** | O "estoque" de memória de onde saem os pedidos dinâmicos |
| **`os_malloc` / `os_free`** | Pedir / devolver um pedaço do estoque |
| **Pilha (stack)** | O "caderno de rascunho" de cada tarefa |
| **Ponteiro** | Uma variável que guarda **onde** algo está na memória, e não a coisa em si |
| **Ficha da tarefa (`tcb_t`)** | O cadastro de cada tarefa: número, prioridade, estado, pilha |
| **Interrupção** | Um "toque de campainha" que faz o processador parar o que está fazendo para atender algo urgente (por exemplo, o relógio) |
| **Breakpoint** | Ponto de parada no simulador para inspecionar valores |
| **Watch** | Janela do MPLAB X que mostra o valor das variáveis |

---

## 8. O que já foi feito (execução em 02/11/2026)

Os passos abaixo já estão no código. **Ainda não foram compilados nem testados**, porque o compilador XC16 não estava disponível; isso precisa ser feito no MPLAB X.

| Passo | Situação | Onde |
|---|---|---|
| C1 – prioridade original na ficha | Feito | `types.h` (campo `task_base_prior`) |
| C2 – preencher ao criar a tarefa | Feito | `kernel.c`, `create_task` |
| C3 – campos do mutex | Feito | `types.h` (`locked`, `owner`, `wait_queue`, `wq_input`, `wq_output`, `wq_count`) |
| C4 – `mutex_init` | Feito | `sync.c` |
| C5 – `mutex_lock` com herança | Feito | `sync.c` |
| C6 – `mutex_unlock` com restauração | Feito | `sync.c` |
| C7 – demonstração Baixa/Média/Alta | **Pendente**: depende do Bloco B (use o prompt da seção 9) | `user_app.c`, `main.c` |
| D1 – ligar alocação dinâmica e heap de 2048 | Feito | `os_config.h` |
| D2 – heap em endereço par | Feito | `mem.c` |
| D3 – ficha guarda só o endereço da pilha | Feito | `types.h` |
| D4 – preparar o heap antes de tudo | Feito | `kernel.c`, `os_config` |
| D5 – pilha pedida ao `os_malloc` | Feito | `kernel.c`, `create_task` |
| D6 – conferir | **Pendente**: rodar os testes D-1 a D-6 no MPLAB X | — |

> **Observação:** os arquivos `.c` do projeto estão salvos na codificação Latin-1 (ISO-8859-1), não em UTF-8. Ao editar fora do MPLAB X, mantenha essa codificação, senão os acentos dos comentários viram símbolos estranhos.

---

## 9. Prompt para juntar o Bloco B com o Bloco C e montar a demonstração

Quando o Bloco B (escalonador por prioridade) estiver disponível, ou se quiser que ele seja feito junto, copie o texto abaixo e cole numa nova conversa com o Claude, aberta na pasta `Sistemas Operacionais Embarcados`.

```text
Você é um engenheiro de software experiente me ajudando no trabalho T1 de Sistemas
Operacionais Embarcados. O projeto é o RTOS `embedded-OS/AdidOS.X` (PIC24FJ128GA010, XC16,
MPLAB X, Proteus). Leia antes:
- CLAUDE.md (raiz da pasta)
- embedded-OS/AdidOS.X/artifacts/T1.pdf (enunciado)
- embedded-OS/AdidOS.X/artifacts/planejamento_t1_parte1.md (Bloco B = passos 4 a 8; Bloco C = passos 9 a 14)
- embedded-OS/AdidOS.X/artifacts/plano_blocos_C_D.md (o que já foi feito nos Blocos C e D, seção 8)

Contexto: os Blocos C (mutex com herança de prioridade) e D (pilha das tarefas alocada com
os_malloc) já estão implementados, mas o passo C7 (demonstração de inversão de prioridade) e
o teste C-11 ficaram pendentes porque dependiam do Bloco B. Não tenho familiaridade com os termos
da área, então explique tudo em linguagem simples.

O que quero, nesta ordem:

1. Analisar o Bloco B:
   - Verifique se `prior_scheduler()` em scheduler.c já está implementado (alguém da dupla pode
     ter feito). Se eu tiver uma versão do Bloco B em outro arquivo/pasta, eu vou te indicar;
     nesse caso, compare com o código atual e junte as duas versões sem perder o que já existe
     dos Blocos C e D.
   - Se não estiver feito, implemente seguindo o planejamento: escolher a tarefa READY de maior
     prioridade e fazer Round-Robin entre as tarefas READY que empatam na maior prioridade
     (começando a busca a partir da tarefa seguinte à `task_running`). Depois troque
     DEFAULT_SCHEDULER para PRIOR_SCHEDULER em os_config.h.

2. Garantir que B e C usam a mesma regra de prioridade:
   - O mutex (sync.c) considera VALOR MAIOR = PRIORIDADE MAIOR. O escalonador tem que usar a
     mesma regra. Se o Bloco B usar a regra contrária, me avise antes de mudar qualquer coisa.
   - A tarefa idle é criada com prioridade 4 em kernel.c (os_config). Com escalonamento por
     prioridade ela passaria na frente de tarefas com prioridade 1 a 3. Resolva isso de forma
     simples (por exemplo, idle com prioridade 0, ou o escalonador só escolher a idle quando
     não houver mais nenhuma tarefa pronta) e me explique a escolha.
   - `prior_scheduler()` sempre precisa retornar um índice válido (a idle, índice 0, se nada
     estiver pronto).

3. Montar a demonstração de inversão de prioridade (passo C7) em user_app.c e main.c:
   - Um mutex global, iniciado com mutex_init em config_user_app.
   - Tarefa Baixa (prioridade 1): pega o mutex, faz um trabalho demorado piscando o LED RE0,
     solta o mutex, depois task_delay.
   - Tarefa Média (prioridade 2): trabalho longo piscando o LED RE1, com task_delay de vez em
     quando para não travar o sistema para sempre.
   - Tarefa Alta (prioridade 3): task_delay curto, depois pega o mutex, pisca o LED RE2, solta
     o mutex.
   - Opcional: mensagens na UART ("Baixa pegou", "Alta esperando", "Alta pegou", etc.).
   - Não ultrapasse MAX_TASKS (5, contando a idle) e lembre que cada tarefa usa 260 bytes do
     heap de 2048 (DYNAMIC_ALLOCATION está ON).
   - Mantenha também pelo menos duas tarefas com a mesma prioridade em algum momento, se for
     fácil, porque o enunciado pede para demonstrar o Round-Robin entre elas.

4. Me dizer como rodar e o que observar, no MPLAB X (janela Watch em
   ReadyQueue.tasks[i].task_prior, task_base_prior, task_state e nos campos do mutex) e/ou no
   Proteus (LEDs e UART), cobrindo:
   - teste C-11 do plano: enquanto a Alta espera o mutex, a Média NÃO roda; a ordem é
     Alta bloqueia -> Baixa termina -> Baixa solta -> Alta roda. A prioridade da Baixa sobe
     para 3 enquanto a Alta espera e volta para 1 ao soltar;
   - comparação: comentando a linha da herança em mutex_lock, a Média passa a atrasar a Alta;
   - os testes do Bloco B do planejamento (passo 8): prioridades diferentes e prioridades iguais.

Regras:
- Antes de escrever código, mostre um plano curto e espere minha aprovação.
- Código simples, como um estudante de graduação faria, sem abstrações extras e com poucos
  comentários. Siga o estilo do código existente.
- Não mexa nos Blocos A e E nem em nada fora do que está descrito aqui.
- Os arquivos .c estão em Latin-1 (ISO-8859-1). Preserve essa codificação ao editar.
- O compilador não roda nesta máquina pela linha de comando; revise o código com cuidado e me
  diga o que eu preciso compilar e testar no MPLAB X.
```
