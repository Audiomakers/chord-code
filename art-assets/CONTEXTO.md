# Chord Code 2.0 · contexto completo para quem vai editar vídeo

Este documento explica o Chord Code inteiro do ponto de vista de quem vai **mostrar** ele em vídeo: o que é, pra quem é, o que cada pedaço da tela faz, o que acontece por dentro quando o usuário clica, como cada coisa deve se mexer e soar, e onde está o arquivo de cada elemento nesta pasta. Tudo foi conferido no código da versão 2.0 (branch do PR #9, `Source/`), então nomes, números, cores e medidas aqui são os de verdade.

> **Regra de ouro pra edição:** o Chord Code é um plugin **clean**, na linha de Output, Ozone e FabFilter. Fundo quase preto, **um** destaque (laranja), cor só onde ela quer dizer alguma coisa. Se a edição ficar colorida, cheia de efeito ou "gamer", ela fugiu da marca.

---

## 1. O produto em 30 segundos

- **O que é:** um plugin (VST3 no Windows, AU/VST3 no Mac, e app standalone) que **cria progressões de acordes** prontas pro beat. Você escolhe tom, escala, estilo e vibe, aperta **GERAR** e ele monta um loop de 2, 4 ou 8 compassos com até 16 acordes, toca com timbres próprios e manda o MIDI pra DAW.
- **Pra quem:** produtor iniciante e intermediário (trap, R&B, funk, lo-fi, house...) que não domina teoria musical e trava na hora de achar acordes bons. Também serve pro produtor experiente que quer ideia rápida.
- **A promessa:** *"Progressões prontas em 1 clique. Acordes de produtor, sem teoria."*
- **A família Audio Makers:** Chord Code (acordes, **laranja**) → Melody Code (melodia, turquesa → roxo) → Bass Code (baixo, verde-limão). Os três usam os mesmos neutros e os mesmos componentes; só muda a cor de destaque. O botão **LINK** liga o Chord Code ao Melody Code: a melodia nasce em cima dos acordes.
- **Fluxo em 6 etapas** (é a espinha de qualquer roteiro): **Contexto** (tom, escala, estilo, vibe) → **Gerar** → **Moldar** (knobs) → **Editar** (piano roll, inspetor) → **Tocar** (play, FX) → **Levar** (arrastar MIDI/WAV, MIDI OUT, LINK).

### Números oficiais (conferidos no código)

| Item | Quantidade | Lista |
|---|---|---|
| Estilos | 17 | Padrão, Pop, Trap, Hip-hop, R&B, EDM, House, Lo-fi, Phonk, Indie, Funk brasileiro, Latin, Cinematic, Jazz, Reggaeton, Afrobeats, Neo soul |
| Vibes | 13 | Padrão, Melancólico, Emocional, Atmosférico, Divertido, Sombrio, Romântico, Nostálgico, Esperançoso, Misterioso, Tenso, Épico, Agressivo |
| Escalas | 9 + automático | Maior, Menor natural, Menor harmônica, Menor melódica, Dórica, Frígia, Lídia, Mixolídia, Frígia dominante |
| Tons | 12 + automático | C a B |
| Timbres | 24 | Piano, Piano Cinema, Piano Lo-fi, Rhodes, Rhodes Suitcase, Wurlitzer, Piano FM 80s, Vibrafone, Órgão House, Pad Quente, Cordas, Stab Deep, Cordas Drill, Pad Escuro, Pad Juno, Pad Dark Trap, Synthwave, Supersaw EDM, Saw Stab, Clav, Bell Keys, Chiptune, 8-bit Arpejo, Game Boy |
| Grooves | 20 + automático | Reto, Humanize, Strum, Arpejo, Arpejo descendo, Arpejo sobe e desce, Arpejo rápido, Pulso, Síncope pop, Contratempo house, Balada, Baixo e acorde, Trap, Tamborzão, Reggaeton, Bossa, Dedilhado, Comping jazz, Groove R&B, Guitarra afro |
| Efeitos | 6 | Filtro (HP/LP), Saturação, Compressor, Estéreo, Delay, Reverb |
| Presets de FX | 9 | Limpo, Sala de R&B, Lo-fi Fita, Pad Gigante, Club Wide, Dark Trap, Vintage Keys, Espaço, Quente |
| Knobs de geração | 5 | Movimento, Complexidade, Tensão, Riqueza, Humanizar |
| Loop | 2, 4 ou 8 compassos | até 16 acordes |
| Batidas de referência | 9 | Trap, Boom bap, Drill, Funk BR, House, Lo-fi, Phonk, Reggaeton, Afrobeats (tocam junto, não vão no MIDI nem no WAV) |
| LINK | 4 canais | Canal 1 a 4 |

Não invente número que não está aqui. Se precisar de outro, peça pra conferir no código.

---

## 2. Conceito visual

**Ideia:** *um estúdio escuro com uma luz laranja acesa.* O fundo é quase preto azulado (`#0B0D11`), os painéis são um tom acima (`#0F1217`) com borda finíssima, e a única luz é o laranja. No topo da janela existe um brilho radial laranja bem escuro (`#1B130C`), como se a luz viesse de cima da tela.

**Três princípios que valem pra cada quadro do vídeo:**

1. **Cor = significado.** Laranja é ação e estado ligado. As três cores de acorde (laranja, areia, rosa) dizem a **função harmônica** do acorde. Não use essas cores como enfeite.
2. **Respiro.** O plugin tem grade de 4 px, cantos arredondados e muito espaço entre painéis (16 px). No vídeo, deixe o plugin respirar no quadro; nunca encoste elemento na borda.
3. **Hierarquia por peso, não por cor.** Títulos em Inter Bold branco, rótulos pequenos em caixa alta cinza-apagado com espaçamento largo, valores em escrita normal. Caixa alta só em rótulos e botões.

**Imagens de conceito:** `01-conceito/` tem o conceito v1, v2 e v3 (27/12). O **v3** foi o aprovado pelo Ed e virou a tela do 2.0. `chord-code-2-0-comercial.png` é a imagem comercial estilo Output.

**O que o Ed pediu e aprovou no visual (histórico):** modelo clean inspirado em Ozone/FabFilter/Output; simetria (grade de 2 colunas: editor | painel de 360 px, alinhados em cima e embaixo); knobs com **níveis fixos**, cada nível com nome; play evidente embaixo do piano roll com a timeline do play; ajuda em **faixa de texto fixa embaixo** (sem popups).

---

## 3. Cores (`03-cores/`)

Arquivos: `tokens.json` (todas as cores com hex, RGB, nome, uso e de onde vem no código), `cores.css` (variáveis CSS), `chord-code.gpl` (paleta pra Inkscape/GIMP/Krita; no After Effects e no Premiere use os hex).

### Destaque
| Cor | Hex | Uso |
|---|---|---|
| Laranja Chord | `#FF5A0A` | início do gradiente, a cor-assinatura |
| Laranja Marca | `#FF7A12` | "CODE" no logo, knobs, estados ligados, tônica |
| Laranja Claro | `#FF8C3A` | fim do gradiente, ícones e valores |
| Âmbar | `#FFB23D` | brilho do gradiente |
| **Gradiente de destaque** | `#FF5A0A` → `#FF9D3B` (85%) → `#FF8C3A` | diagonal, de **baixo-esquerda pra cima-direita**. Só no GERAR, no ícone e no logo |

### Função dos acordes (a cor de cada acorde em todo lugar)
| Função | Hex | O que significa musicalmente | Como explicar no vídeo |
|---|---|---|---|
| **Tônica** | `#FF7A12` laranja | repouso, "casa" (I, vi, iii) | "o acorde que soa como chegar em casa" |
| **Subdominante** | `#E6B26A` areia | afasta, abre caminho (IV, ii) | "o acorde que sai de casa" |
| **Dominante** | `#FF5470` rosa | tensão, pede resolução (V, vii°) | "o acorde que puxa de volta" |

Essa é a melhor ferramenta didática do produto: dá pra mostrar uma progressão inteira e o público entende a "história" só pelas cores (laranja → areia → rosa → volta pro laranja).

### Neutros
Fundo `#0B0D11` · Painel `#0F1217` · borda do painel `#1C2029` · campo `#141820` · borda do campo `#232834` · seletor `#0D1015` · célula ativa `#222834` · hover `#1F242E` · borda `#262B36`.

### Texto
Principal `#F2F4F8` · tinta dos botões `#D6DBE4` · secundário `#9AA3B2` · apagado `#5F6878` · texto em cima do laranja `#FFF4EA`.

### Sinais
Verde ao vivo `#3DDC84` (SYNC com sinal, licença ok, base do medidor) · vermelho gravar `#FF3B3B` · amarelo atualização `#FFD23A` (bolinha pulsando) · erro `#FF6B5E`.

**Nunca:** preto puro `#000`, branco puro em textos grandes (use `#F2F4F8`), outros laranjas "parecidos", gradiente arco-íris, neon azul/roxo (roxo é do Melody Code, verde-limão é do Bass Code).

---

## 4. Tipografia (`04-tipografia/`)

**Inter** (licença OFL, pode usar e distribuir; arquivos `.otf` e licença na pasta). É a fonte embutida no plugin.

| Estilo | Peso | Tamanho no plugin (tela 1600 × 990) | Uso |
|---|---|---|---|
| Logo "CHORD CODE" | Bold 700 | 22 | cabeçalho |
| Nome do acorde no inspetor | Bold 700 | 44 | "Fm9" grande |
| Botão GERAR | SemiBold 600, espaçamento +8% | 22 | o único botão herói |
| Posição do play | SemiBold | 22 | "3.2.1" |
| Nome do acorde no bloco | SemiBold | 18 (14 nos blocos estreitos) | faixa de acordes |
| Valor de chip/knob | SemiBold | 15 a 16 | "Menor natural", "Normal" |
| Texto de botão | SemiBold, +4% | 15 | VARIAÇÃO, ALEATÓRIO, MIDI, WAV |
| Rótulo (overline) | SemiBold, CAIXA ALTA, +8% | 10,5 a 13 | TOM, ESCALA, MOVIMENTO |
| Grau romano | SemiBold | 12 | "IV", "vii°" |
| Texto de ajuda | Regular 400 | 14 | faixa de ajuda |

**Regra de escrita (do sistema Audio Makers UI):** valores em escrita normal ("Menor natural", "Romântico"); caixa alta só em rótulos e botões ("ESCALA", "GERAR"). Siglas e notas ficam como são: R&B, EDM, BPM, MIDI, WAV, C#, Bb.

**No vídeo:** títulos em Inter Bold/ExtraBold, legendas em Inter SemiBold. Espaçamento largo (+8%) só em textos curtos em caixa alta.

---

## 5. Logo (`02-marca/`)

- **Ícone:** quadrado com cantos arredondados (raio 10 em 38), gradiente de destaque, com **4 barras verticais** escuras (`#160904`) de alturas 10, 20, 14 e 24. As barras lembram um equalizador e, ao mesmo tempo, as notas empilhadas de um acorde.
- **Wordmark:** "CHORD" em branco `#F2F4F8` + "CODE" em laranja `#FF7A12`, Inter Bold. Em fundo claro: "CHORD" preto `#0B0D11` + "CODE" `#FF5A0A`.
- **Versões:** horizontal, vertical, wordmark, ícone, branco, preto; em SVG (texto em curvas) e PNG.
- **Espaço de proteção:** no mínimo meia altura do ícone em volta.
- **Animação sugerida do logo:** as 4 barras sobem do zero uma de cada vez (escalonadas 60 a 80 ms, com leve overshoot), depois o wordmark entra da esquerda com fade. Com música, as barras podem pulsar no tempo (a `07-codigo/animacao` já faz isso: cada barra oscila ±18% no BPM).

Não distorça, não troque a cor das barras, não ponha sombra colorida, não gire.

---

## 6. A tela, pedaço por pedaço (`05-interface/`)

A tela de desenho do plugin é **1600 × 990** (a janela abre menor e escala tudo junto). `mapa-da-tela.png` mostra os 16 pedaços numerados em cima de uma tela real; `mapa-da-tela.json` tem a posição e o tamanho de cada um (use pra fazer zoom/recorte exatos no After Effects); `mapa-da-tela-camada.svg` é só a camada dos números, pra sobrepor.

Layout geral: cabeçalho (altura 68) → **duas colunas** alinhadas: editor (1176 de largura) | inspetor (360); embaixo, knobs (1176) | ações (360); no pé, a faixa de ajuda.

### Cabeçalho
1. **Logo** · ícone 30 px + "CHORD CODE".
2. **Abas ACORDES | FX** · troca a tela de baixo entre o editor e a página de efeitos.
3. **Contexto: TOM, ESCALA, ESTILO, VIBE** · quatro "chips" (rótulo pequeno em cima, valor embaixo, setinha). Cada um abre um menu. Passando o mouse aparece um **cadeado**: travado, o ALEATÓRIO não mexe nele (o chip ganha borda laranja).
   - TOM: a nota "casa". Trocar transpõe os mesmos acordes. Automático sorteia a cada GERAR.
   - ESCALA: Maior aberta/alegre, Menor natural mais triste, Dórica jazzy, Frígia sombria, Lídia sonhadora. Vale no próximo GERAR.
   - ESTILO: decide os caminhos de acordes, quantos acordes cabem, as transições (ii-V no Jazz e no R&B), o groove e o swing.
   - VIBE: puxa pra um clima e muda quais acordes de fora do tom aparecem.
4. **Batida, Teclado MIDI, Histórico** · três botões de ícone. Batida = toca uma batida de referência junto (não exporta). Teclado MIDI = Notas / Acordes do tom (cada tecla vira um acorde da escala) / Teclas brancas (C a B = graus I a VII). Histórico = volta pras últimas progressões.
5. **LINK** · manda o loop (tom, escala, acordes, BPM) pra um canal (1 a 4). No Melody Code, no mesmo canal, a melodia nasce em cima destes acordes. Ligado: pill com borda laranja e texto "LINK · 1".
6. **SYNC** · com a DAW tocando, o Chord Code segue a timeline e o BPM dela. Bolinha **verde com halo** = recebendo sinal; cinza = sem sinal. Desligado mostra "92 BPM · LIVRE".
7. **MIDI OUT** · manda as notas pra DAW enquanto toca (gravar numa faixa MIDI ou tocar outro instrumento).
8. **Configurações** · BPM manual, tamanho da janela, licença, atualizações, manual em PDF.

### Editor (coluna da esquerda)
9. **Título "PROGRESSÃO"** + resumo ("8 ACORDES · 4 COMPASSOS · R&B") + seletor **Compassos 2 | 4 | 8** + seletor **Camada Tudo | Acordes | Baixo | Separado**.
   - De 4 pra 8 compassos o loop ganha uma **resposta**: a segunda metade repete a primeira e fecha diferente, ou vira frase nova.
   - Camada: Tudo (acordes com baixo), Acordes (sem baixo), Baixo (só a nota mais grave, pra um 808), Separado (MIDI em duas faixas, baixo no canal 2).
10. **Faixa de acordes** · uma fila de **blocos**, um por acorde, do tamanho exato da duração dele. Cada bloco: listra de 3 px na cor da função à esquerda, nome do acorde (ex. "Fm9"), grau romano embaixo na cor da função (ex. "i", "IV", "vii°"). O **bloco escolhido** ganha fundo tingido (16%) e borda na cor da função, com dois botões: **regerar** (troca só esse acorde) e **cadeado** (trava ele: GERAR e VARIAÇÃO mantêm). A **divisa** entre blocos pode ser arrastada (muda onde um acorde termina, de meio em meio tempo). Acordes de transição (que o ritmo harmônico adicionou pra preparar o próximo) aparecem com o nome um pouco mais apagado.
11. **Piano roll** · teclado vertical à esquerda (teclas claras `#C9CDD6`, pretas `#1A1D24`, marcação C2, C3...), régua com números dos compassos em cima, linhas de tempo (mais fortes a cada compasso). Cada nota é uma barra arredondada na cor da função do acorde (68% de opacidade; o acorde escolhido fica 100% com um brilho em volta). Arrastar a nota pra cima/baixo troca a altura; duplo clique apaga ou cria nota. O **cursor de play** é uma linha branca com um triângulo em cima.
12. **Transporte** · **PLAY** grande branco redondo (64 px; tocando vira STOP), botão stop, botão de som de prévia, **POSIÇÃO** ("3.2.1" = compasso.tempo.semicolcheia), **faixa-resumo** (o loop inteiro em blocos coloridos; o acorde que está tocando acende a 90%, os que já passaram ficam a 50%), DURAÇÃO ("4 comp."), knob **MASTER** com medidor (verde embaixo → laranja em cima). ESPAÇO = play/stop.

### Inspetor (coluna da direita, em cima)
13. **Inspetor do acorde** · "ACORDE 1 DE 8" (+ "· TRANSIÇÃO" ou "· EDITADO"), o **nome grande** (Inter Bold 44), selo com grau + função (ex. "i · Tônica", fundo 15% na cor da função), **chips das notas** (F, G#, C, D#, G), **FORMA** (Fechado, Aberto, Drop 2, Spread), **INVERSÃO** (Raiz, 1ª, 2ª), **OITAVA** (−1, 0, +1), **TROCAR POR** (até 4 sugestões, cada uma com o motivo: "mais simples", "mesma função", "empréstimo frígio", "mais rico"; passar o mouse já toca a sugestão), e no pé **GROOVE** e **SOM DE PRÉVIA** com setinhas.

### Knobs (embaixo, esquerda)
14. **5 knobs de geração**, todos de **níveis fixos**: o arco é dividido em segmentos (um por nível) com uma bolinha por nível; os segmentos até o nível atual ficam laranja; embaixo, o mínimo e o máximo, o título e o **nome do nível em laranja**.

| Knob | Níveis | O que cada nível faz | Quando vale |
|---|---|---|---|
| **MOVIMENTO** | Parado · Leve · Normal · Muito · Máximo | 1 acorde por compasso → menos trocas → ritmo típico do gênero → mais transições e alternâncias → 2 acordes por compasso com ii-V e passagens | no próximo GERAR |
| **COMPLEXIDADE** | Auto · Simples · Colorido · Rico · Sofisticado | o gênero escolhe → tríades → add9, sus e sextas → sétimas e nonas → nonas, onzes e trezes (jazz) | **na hora**, sem trocar a base (C continua C: C, Cmaj7, Cmaj9...) |
| **TENSÃO** | Auto · Nenhuma · Leve · Média · Alta | o que o gênero usa → só a escala → um empréstimo comum → dominantes secundárias e ii-V → trítono, diminutos e empréstimos raros | no próximo GERAR |
| **RIQUEZA** | Enxuto · Normal · Cheio · Enorme | baixo + 3 vozes → voicing do gênero → oitava no grave → oitava e quinta no grave, nota dobrada no agudo | na hora |
| **HUMANIZAR** | Off · Leve · Médio · Solto | tudo no grid → pequenas variações → strum e tempo mais soltos → como alguém tocando ao vivo | na hora |

Os SVGs de **todos os níveis de todos os knobs** estão em `06-elementos-vetor/knobs/` (23 arquivos). Pra animar um knob girando, troque os quadros em sequência (cada troca de nível = um "clique" de 80 a 120 ms com o ponteiro girando).

### Ações (embaixo, direita)
15. **VARIAÇÃO** (mantém ritmo e clima, troca alguns acordes por outros da mesma função), **ALEATÓRIO** (sorteia tom, escala, estilo, vibe, complexidade, tensão, menos o que tem cadeado, e gera), **GERAR** (o botão herói: gradiente laranja, 324 × 92, ícone de brilho), **MIDI** e **WAV** (blocos com borda tracejada e "pegador" de 6 pontinhos: **arraste pra DAW** ou clique pra salvar).

### Rodapé
16. **Faixa de ajuda** · uma linha fixa com um "?" laranja: explica o que está embaixo do mouse. Ótima pra legenda dentro do próprio plugin em tutoriais.

### Página FX
Aba FX: 6 módulos (Filtro HP/LP, Saturação, Compressor, Estéreo, Delay, Reverb), cada um com visualização própria (curva de filtro, onda, etc.), knobs contínuos, liga/desliga, e uma fila de **9 presets** em chips (o escolhido fica laranja). O transporte e o MASTER vão junto pra essa página. Telas: `05-interface/telas-4x/tela-fx.png` e recortes `fx-*.png`.

### Arquivos de interface
- `telas-4x/` · **prints reais do plugin, gerados hoje (31/12) do código atual**, a 4800 × 2968 (3x da tela de desenho): `tela.png` (padrão), `tela-rnb.png` (R&B romântico tocando, cursor no meio), `tela-jazz.png`, `tela-trap.png`, `tela-8.png` (8 compassos, tom e escala no automático, complexidade sofisticado), `tela-fx.png` (FX com preset Sala de R&B), `tela-840.png` e `tela-1680.png` (tamanhos de janela), `settings.png` (configurações).
- `recortes-transparentes/` · 17 recortes em PNG com fundo transparente (GERAR, knobs, faixa de acordes, painel do acorde, transporte, módulos de FX). São de 28/12, antes do botão LINK, mas os recortes não mostram o cabeçalho, então continuam iguais.
- `telas-com-sombra/` · telas inteiras com sombra, fundo transparente, prontas pra pôr em cima de qualquer fundo (28/12: o cabeçalho ainda não tem o LINK; pra um close no cabeçalho use `telas-4x/`).

---

## 7. Elementos em vetor (`06-elementos-vetor/`)

224 SVGs gerados **a partir das mesmas medidas e cores do código** (`07-codigo/ferramentas/gerar-vetores.py`), com texto já em curvas (abrem iguais no Illustrator, Figma, After Effects, Inkscape, sem precisar da fonte). Tamanho real em px da tela 1600 × 990: no After Effects, importe e use "Rasterização contínua" pra escalar sem perder nitidez. `PREVIA.png` mostra todos lado a lado.

| Pasta | O que tem | Estados |
|---|---|---|
| `icones/branco`, `laranja`, `cinza` | os 27 ícones do sistema (grade 24, traço 1,75, cantos arredondados, estilo Lucide) | 3 cores |
| `botoes/` | GERAR (normal, hover, pressionado, e uma versão larga 1000 × 200 pra vídeo), VARIAÇÃO, ALEATÓRIO, PLAY (parado, hover, tocando), botões de ícone (batida, teclado MIDI, histórico, configurações, stop, prévia), MIDI e WAV de arrastar | normal / hover / ligado |
| `cabecalho/` | logo do cabeçalho, chips TOM/ESCALA/ESTILO/VIBE, pills SYNC/MIDI OUT/LINK, abas ACORDES/FX | normal / hover / travado / ligado / com sinal |
| `editor/` | piano roll completo de **10 progressões reais** + versões "tocando" e "travado", faixa-resumo de cada uma, cursor de play, teclado de 3 oitavas, seletores de compassos e camada, faixa de ajuda | |
| `acordes/` | bloco de acorde nas 3 funções (normal, selecionado, travado, selecionado+travado, estreito), nota do piano roll, selo de função | |
| `knobs/` | os 5 knobs em **cada nível** | 23 quadros |
| `inspetor/` | Forma, Inversão, Oitava (cada opção), chips de notas | |
| `paineis/` | os 4 painéis de fundo no tamanho real | |

Medidas que se repetem: cantos 10 (chips, botões, blocos), 16 (painéis), 12 (GERAR), 7 (célula de seletor), 3 (notas); bordas 1 px; altura de chip 40, de botão 44, de bloco 56.

---

## 8. Código pra animar (`07-codigo/`)

- `dados/progressoes-exemplo.json` · **10 progressões geradas pelo motor real** do Chord Code (Pop, Trap, R&B, Jazz, House, Lo-fi, Funk BR, Cinematic 8 compassos, Neo soul 8 compassos, Padrão 2 compassos). Cada acorde tem nome, grau, função, início e duração (em tempos, 4 por compasso), se é transição, e as notas MIDI (60 = Dó central). Use isso pra qualquer animação: os acordes da tela do vídeo vão ser acordes de verdade que o plugin faz. Exemplo, R&B romântico em Fá menor: **Fm9 → D#m7 → G#7 → C#maj7 → Gm7b5 → C9 → Gm7b5 → C7sus4**.
- `ferramentas/exportar-progressoes.cpp` · o programa que gerou o JSON (compila só com o motor do plugin; troque estilo, vibe, tom pra gerar outras).
- `ferramentas/gerar-vetores.py` · gera todos os SVGs da pasta 06 de novo (se uma cor ou medida mudar no plugin, é só rodar).
- `animacao/animacao-gerar.html` · **cena pronta**: fundo com brilho, logo, botão GERAR que entra, é clicado (com onda laranja), os acordes caem na faixa um por um, as notas crescem da esquerda pra direita, o cursor varre o loop no BPM, o acorde que toca acende (no bloco, nas notas e nas teclas do teclado) e o nome dele aparece grande com o selo da função. Abra no navegador (precisa servir a pasta, ver `animacao/LEIA.md`) ou exporte em MP4 com `render.cjs`. Formatos 16x9, 9x16, 1x1. Exemplos prontos em `animacao/saida/`.
- `cores.css` (em `03-cores/`) · as variáveis pra qualquer HTML/motion em código.

---

## 9. Som (`08-som/`)

- `timbres/` · os **24 timbres** do plugin, cada um tocando o mesmo trecho de 4 s (MP3 320 kbps, gerados do código hoje). Bons pra montar um "passeio pelos timbres" com o nome de cada um na tela.
- `loop-exemplo-progressao.mp3` · 8 s de um loop do plugin com o som padrão.
- **Batidas de referência NÃO estão aqui de propósito:** elas usam samples de terceiros cuja licença não permite redistribuir. Pra vídeo com batida, grave a tela com o som saindo do plugin ou use uma batida própria.

**Como o som se comporta (importante pra sincronizar):** o Chord Code **só toca no play** e para na hora no stop. Mexer num knob ou chip **não toca nada sozinho** (exceto o "Ouvir" do botão direito e passar o mouse nas sugestões de TROCAR POR). Então, no vídeo, som de acorde só aparece quando o cursor de play está andando. Na edição, alinhe a entrada de cada acorde (o bloco acendendo) com o ataque do som.

---

## 10. O que acontece por dentro (pra narrar e explicar)

Isso é a parte "técnica" que dá credibilidade em vídeo, explicada de um jeito que cabe numa frase:

1. **Escolher o contexto.** Tom + escala definem as 7 notas "da casa". Estilo e vibe escolhem um **perfil de gênero** (são 17 perfis no código), que diz: quais caminhos de acordes aquele gênero usa (escritos em graus, tipo "1 | 6 | 4 | 5"), quantos acordes cabem em 4 compassos, que tipo de transição ele faz, qual groove e qual swing.
2. **GERAR.** O motor sorteia um caminho do perfil, decide o **ritmo harmônico** (quando cada acorde troca: uma vez por compasso, ou com transições, alternâncias, suspensões, ii-V, conforme o MOVIMENTO), escolhe a **cor** de cada acorde (tríade, 7ª, 9ª... pela COMPLEXIDADE), decide se sai da escala (TENSÃO), monta as **vozes** de cada acorde de forma que as notas andem pouco de um acorde pro outro (condução de vozes) e dá uma nota pro resultado. Ele também **lembra** das últimas progressões pra não repetir.
3. **A cor de cada acorde** vem da função dele no tom: tônica, subdominante ou dominante.
4. **8 compassos** = pergunta e resposta: a segunda metade repete a primeira e fecha diferente, ou vira uma frase nova.
5. **Mexer não estraga:** regra do Ed, mudar parâmetro **nunca** gera progressão nova. Knob de cor (Complexidade, Riqueza, Humanizar), Estilo e Vibe **recolorem** os mesmos acordes; o caminho novo só vem no GERAR. Ótima frase pra vídeo: *"Mexer num knob nunca troca os seus acordes. Só o GERAR cria um loop novo."*
6. **Tocar:** o groove (arpejo, strum, tamborzão, comping de jazz...) define **como** as notas do acorde são tocadas no tempo; o timbre é sintetizado no próprio plugin; os FX passam por cima; o MASTER controla o volume final.
7. **Levar:** arrastar MIDI (já com groove, humanizar e camada) ou WAV pra DAW; MIDI OUT manda ao vivo; SYNC segue a timeline da DAW; LINK manda pro Melody Code.

---

## 11. Movimento: como animar o Chord Code

Tudo no plugin é **rápido, seco e preciso**, sem quique exagerado. Use isto como guia:

| O quê | Como | Duração e curva |
|---|---|---|
| Entrar painel/tela | sobe 20 a 30 px + fade | 400 a 500 ms, ease-out cúbica |
| Botão GERAR aparecer | escala 0 → 1 com leve overshoot | 500 a 600 ms, ease-out-back (≈1,6) |
| Clique no GERAR | escurece 10% e encolhe pra 96% por 1 a 2 quadros; uma onda laranja de 2 px sai do centro e some | 140 ms + onda 700 ms |
| Acordes surgindo depois do GERAR | um bloco por vez, da esquerda pra direita, cada um sobe 18 px + fade | 110 ms entre blocos, 450 ms cada |
| Notas do piano roll | crescem da esquerda pra direita junto com o bloco | 450 ms, ease-out |
| Cursor de play | linha branca anda **linear**, no BPM real | 1 compasso = 4 tempos; a 92 BPM, 2,6 s por compasso |
| Acorde tocando | bloco ganha fundo tingido + borda; notas vão de 68% pra 100% com brilho; teclas do teclado acendem na cor da função | troca seca, sem fade (como no plugin) |
| Knob mudando de nível | troca de quadro de nível, ponteiro gira | 80 a 120 ms por nível |
| Chip abrindo menu / hover | borda clareia `#232834` → `#2C3240` | instantâneo |
| SYNC com sinal | bolinha verde com halo 25% | pode pulsar devagar (1 s) |
| Atualização | bolinha amarela pulsando | ciclo de ~1 s |

**Câmera:** zooms lentos e retos (ease-in-out, 1 a 1,5 s) do quadro inteiro pra um pedaço (use as coordenadas do `mapa-da-tela.json`). Evite rotação 3D forte, tremida e blur de movimento exagerado. Um leve "parallax" de profundidade (tela na frente, fundo com brilho atrás) combina.

**Transições entre cenas:** corte seco no tempo da música, ou um "wipe" laranja rápido (o gradiente de destaque varrendo da esquerda pra direita em 300 ms).

---

## 12. Formatos e fundos

- `09-fundos/` · fundos com o brilho laranja em 1920 × 1080, 2560 × 1440, brilho lateral, quadrado 1080, feed 1080 × 1350 e story 1080 × 1920.
- `10-pecas-prontas/` · post de feed, story, banner 1920 × 1080, thumbnail de YouTube e anúncio do FX (28/12).
- **Margens seguras:** 16:9 deixe 96 px nas laterais; 9:16 deixe 220 px em cima e 340 px embaixo livres (interface do Reels/TikTok).
- **No 9:16**, o plugin inteiro fica pequeno: prefira mostrar **pedaços** (faixa de acordes + piano roll, o GERAR, um knob) em vez da tela toda.

---

## 13. Textos prontos e tom de voz

**Tom:** direto, de produtor pra produtor, sem teoria pesada, em português do Brasil. Frases curtas. "Você" (nunca "o usuário").

Títulos que já foram aprovados nas peças: *Progressões prontas em 1 clique.* · *Seus acordes em 1 clique.* · *Acordes de produtor, sem teoria.* · *Gere. Molde. Leve pra DAW.* · *O loop de acordes que faltava no seu beat.* · *Agora com FX.*

Uma linha: *O Chord Code cria progressões de acordes no tom, no gênero e no clima que você escolher, toca com timbres próprios e manda o MIDI direto pra sua DAW.*

Destaques: ritmo harmônico de verdade (os acordes trocam no tempo do gênero, com transições) · piano roll com edição de nota, cadeado, dividir, trocar e gravar do teclado · mexer num knob nunca troca seus acordes · MIDI OUT ao vivo · tela de FX com presets.

Chamadas: *Toque no link e baixe.* · *Teste no seu próximo beat.*

---

## 14. Ideias de cena (roteiros-base)

1. **"1 clique, 4 acordes" (15 s, 9:16):** tela preta → logo monta → chips de contexto aparecem (Trap · Lá menor · Sombrio) → close no GERAR → clique → acordes caem → play, cursor andando, nome do acorde grande trocando no tempo → CTA.
2. **"As cores contam a história" (30 s):** mostrar uma progressão e explicar laranja = casa, areia = sai de casa, rosa = puxa de volta; o cursor passa e cada cor acende no tempo do som.
3. **"Knob não estraga" (20 s):** girar COMPLEXIDADE de Simples até Sofisticado e mostrar o nome do acorde mudando (C → Cadd9 → Cmaj7 → Cmaj9) **sem** a progressão mudar.
4. **"Passeio pelos timbres" (30 s):** mesma progressão, troca de timbre a cada 1 compasso usando `08-som/timbres`, com o nome do timbre no SOM DE PRÉVIA.
5. **"Arrasta e pronto" (10 s):** pegar o bloco MIDI tracejado e arrastar pra uma timeline de DAW (gravar a tela real pra essa parte).
6. **"Chord + Melody" (20 s):** LINK · 1 ligando, corte pro Melody Code no mesmo canal gerando a melodia em cima (pedir as telas do Melody 2.0 se for usar).

---

## 15. Cuidados

- O produto se chama **Chord Code** (não "Chord Code Pro" nos vídeos do 2.0; "Pro" é nome antigo da versão paga contra o Mini).
- Plataforma: **VST3 no Windows e app standalone**; já existe build de Mac (.pkg), mas confirme com o Ed antes de prometer Mac num anúncio.
- Não mostrar e-mail de cliente nem tela de licença com dados reais (o print de configurações usa "cliente@exemplo.com").
- Não usar as batidas de referência em áudio exportado (licença dos samples).
- Os acordes na tela precisam ser acordes que o plugin faz: use o JSON ou grave a tela real.
