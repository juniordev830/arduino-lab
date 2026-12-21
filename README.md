# Arduino Lab

**Navegação** · [Experimento disponível](#experimento-disponível) · [Boas práticas de segurança](#boas-práticas-de-segurança) · [Estrutura](#estrutura) · [Código e estudo](docs/ENGENHARIA_REVERSA.md)

Laboratório de experimentos de eletrônica, programação embarcada e automação com Arduino usando **C e C++**.

## Mapa da arquitetura

<!-- mapa-arquitetura: referencia-2026-12-17 -->

São três sketches independentes. Os testes em computador exercitam a lógica sem placa; o CI também compila para Arduino Uno, sem validar o circuito físico.

```mermaid
flowchart TD
  subgraph MAPA["Fluxo do projeto"]
    A("Sketch de pisca-pisca<br/>experiments/blink/blink.ino")
    B("Leitura do botão em D2<br/>experiments/button-debounce/button-debounce.ino")
    C("Filtro de rebote em C<br/>experiments/button-debounce/debounce.c")
    D("Entrada no monitor serial<br/>experiments/serial-blink/serial-blink.ino")
    E("Ajuste do intervalo<br/>experiments/serial-blink/timing.h")
    F("LED integrado<br/>LED_BUILTIN")
    G("Simulador de botão no computador<br/>tools/debounce_sim.c")
    A -->|"alterna"| F
    B -->|"envia leitura e tempo"| C
    C -->|"devolve o estado estável"| B
    B -->|"acende quando o botão é pressionado"| F
    G -->|"reusa o filtro com amostras de texto"| C
    D -->|"verifica se chegou a hora de alternar"| E
    D -->|"alterna sem bloquear o monitor serial"| F
  end
  classDef card fill:#f1f3ff,stroke:#8b80ad,color:#222440
  classDef output fill:#e6f4ea,stroke:#82a993,color:#20362b
  class A,B,C,D,E,G card
  class F output
  style MAPA fill:#e4e8fb,stroke:#9b8cba,color:#232642
```

O [simulador](tools/debounce_sim.c) e o [sketch do botão](experiments/button-debounce/button-debounce.ino) chamam o mesmo [módulo de debounce](experiments/button-debounce/debounce.c). O simulador imprime eventos no terminal e não aciona o LED. No pisca-pisca serial, a [função de temporização](experiments/serial-blink/timing.h) só decide se chegou a hora de alternar; quem aciona o LED é o [sketch](experiments/serial-blink/serial-blink.ino).

## Experimento disponível

### [Blink — LED integrado](experiments/blink/README.md)

O primeiro experimento usa apenas o LED integrado da placa (LED_BUILTIN), sem componentes ou ligações externas. Consulte as instruções antes de compilar e carregar o sketch.

### [Button debounce — botão com pull-up](experiments/button-debounce/README.md)

O segundo experimento lê um botão em D2 com INPUT_PULLUP. A lógica de debounce de 35 ms usa um módulo em **C11**, integrado ao sketch Arduino e testável em computador sem placa.


### [Serial Blink — LED sem bloqueio](experiments/serial-blink/README.md)

Terceiro experimento: temporização do LED integrado com `millis()`, comandos simples no monitor serial e teste portável de estouro do contador. O CI compila para Arduino Uno e executa o teste C++ nativo.

## Boas práticas de segurança

- Selecione o modelo exato da placa e verifique seus limites elétricos antes de ligar qualquer circuito.
- Não conecte componentes diretamente a uma alimentação sem conferir tensão, corrente e polaridade.
- Nunca conecte a rede elétrica residencial a uma placa Arduino.
- Documente placa, tensão, componentes, pinos e esquema em cada novo experimento.
- Teste o sketch em bancada e mantenha fios e circuitos desligados durante alterações de montagem.

## Estrutura

```text
experiments/
└── blink/
    ├── blink.ino
    └── README.md
```

## Testes nativos em C

Sem placa conectada, rode:

```bash
gcc -std=c11 -Wall -Wextra -Werror -pedantic tests/debounce_test.c experiments/button-debounce/debounce.c -o debounce_test
./debounce_test
```

O teste verifica ruídos do botão, acionamento, soltura e o retorno de `millis()` ao zero. O GitHub Actions compila o módulo em C e o sketch para Arduino Uno.

### Simulador de botão em C

Você também pode simular o circuito sem uma placa física. Cada linha representa `milissegundos nivel`, onde `0` indica botão pressionado e `1` indica botão solto (`INPUT_PULLUP`):

```bash
gcc -std=c11 -Wall -Wextra -Werror -pedantic tools/debounce_sim.c experiments/button-debounce/debounce.c -o debounce_sim
./debounce_sim < tests/debounce_samples.txt
./debounce_sim --threshold-ms 50 < tests/debounce_slow_samples.txt
```

Com o padrão de **35 ms**, a saída esperada é `50 PRESSED` e `90 RELEASED`. Com **50 ms**, o segundo conjunto produz `65 PRESSED` e `120 RELEASED`. O simulador verifica os dados de entrada, rejeita tempos fora de ordem e permite ajustar o intervalo de debounce de **1 a 10.000 ms**. Os testes automáticos comparam a saída aos eventos esperados.

Para anotar um roteiro, inclua linhas vazias ou comentários com `#` no início
da linha (espaços antes de `#` são permitidos). Comentários na mesma linha
de uma amostra continuam inválidos.

Experimentos futuros devem ser adicionados em pastas independentes para manter instruções e circuitos isolados.

## Verificação antes de contribuir

O [guia de validação](docs/GUIA_DE_VALIDACAO.md) descreve o estado do código, as verificações reproduzíveis e os riscos a observar ao revisar novas alterações.

## Código e roteiro de estudo

Por que uma transição de botão precisa de estabilidade e como testá-la sem hardware? O [guia de engenharia reversa](docs/ENGENHARIA_REVERSA.md) reúne o mapa dos módulos e uma pergunta técnica baseada no projeto.

Mantido por [João Junior](https://github.com/juniordev830).
