# Audio Makers LINK, formato 1

O LINK liga o Chord Code ao Melody Code e ao Bass Code (o conjunto: acordes no Chord, melodia no Melody, baixo no Bass). O Chord Code publica o loop que está tocando agora; o Melody Code, no mesmo canal, lê esse loop e gera a melodia em cima do tom, da escala e dos acordes.

Hoje só o lado do Chord Code existe (2.0). O lado do Melody Code entra na próxima atualização dele.

## Como funciona

- No Chord Code, o botão **LINK** no topo escolhe um canal: Desligado, Canal 1, 2, 3 ou 4. O canal fica salvo no projeto da DAW.
- Com um canal ligado, o Chord Code grava um arquivo JSON por canal:
  - Windows: `%APPDATA%\Audio Makers\Link\canal-N.json`
  - macOS: `~/Library/Application Support/Audio Makers/Link/canal-N.json`
- Ele grava quando o loop muda (GERAR, edição, histórico, tamanho do loop), quando o BPM ou o canal muda, e a cada 5 s para mostrar que continua aberto.
- A gravação é atômica: escreve `canal-N.tmp` e move por cima do `.json`. Quem lê nunca vê meio arquivo.
- Por que arquivo e não memória compartilhada: funciona em qualquer DAW e também quando a DAW roda cada plugin em um processo separado (bridge do FL Studio, sandbox do Bitwig).

Dois Chord Codes no mesmo canal: vale o último que gravou. O campo `instance` diz qual foi.

## O arquivo

```json
{
  "format": "audiomakers.link",
  "version": 1,
  "source": "Chord Code",
  "sourceVersion": "2.0.0",
  "instance": "{uuid desta instância do plugin}",
  "updated": 1767000000000,
  "serial": 42,
  "key": 0,
  "keyName": "C",
  "scale": "naturalMinor",
  "scaleName": "MENOR NATURAL",
  "scaleNotes": [0, 2, 3, 5, 7, 8, 10],
  "bpm": 120.0,
  "bars": 4,
  "beatsPerBar": 4,
  "loopBeats": 16.0,
  "style": "R&B",
  "mood": "PADRÃO",
  "chords": [
    { "start": 0.0, "length": 4.0, "name": "Cm9", "root": 0,
      "notes": [48, 55, 58, 62, 63], "bass": 48, "degree": "i", "function": "tonic" }
  ],
  "bassLine": [
    { "start": 0.0, "length": 1.5, "note": 48, "velocity": 100 }
  ]
}
```

| Campo | O que é |
|---|---|
| `format`, `version` | Sempre `audiomakers.link`. Leitor ignora o arquivo se `version` for maior do que ele conhece. |
| `updated` | Milissegundos desde 1970. Mais de 15 s parado = remetente fechado ou desligado ("sem sinal"). |
| `serial` | Cresce a cada mudança do loop. Para saber se precisa reler, compare com o último lido. |
| `key`, `keyName` | Tônica, classe de altura 0 a 11 (C = 0). |
| `scale` | Id fixo: `major`, `naturalMinor`, `harmonicMinor`, `melodicMinor`, `dorian`, `phrygian`, `lydian`, `mixolydian`, `phrygianDominant`. `scaleName` é só para mostrar. |
| `scaleNotes` | As 7 classes de altura da escala, a partir da tônica. |
| `bpm` | O BPM em uso (da DAW com SYNC, ou o livre). |
| `bars`, `beatsPerBar`, `loopBeats` | Tamanho do loop. Tempos são em batidas (semínimas). |
| `style`, `mood` | Gênero e vibe escolhidos no Chord Code, para o Melody escolher um jeito parecido. |
| `chords[].start`, `length` | Onde o acorde está no loop, em batidas. Os acordes não se sobrepõem e cobrem o loop. |
| `chords[].notes` | Notas MIDI como o Chord Code toca, do grave pro agudo (já com forma, inversão e oitava). |
| `chords[].bass` | A nota mais grave. |
| `chords[].degree` | Grau em algarismo romano (`i`, `IV`, `bVII`, `ii°`). Minúsculo = menor. |
| `chords[].function` | `tonic`, `subdominant` ou `dominant`. |
| `bassLine[]` | O baixo como o Chord Code toca (com o groove e o humanizar), nota por nota, em batidas. É o que o Bass Code vai ler. Mudanças só de groove chegam em até 5 s. |

## Plano para o Melody Code

1. Copiar `Source/Link.h` e `Source/Link.cpp` do Chord Code como estão (não dependem de nada do Chord Code).
2. Um seletor LINK (Desligado / Canal 1–4) no topo, com ponto verde quando chega sinal e cinza quando está velho (`updated` > 15 s).
3. Timer de ~500 ms lê o arquivo do canal; quando `serial` mudar, guarda o loop recebido.
4. Com LINK ligado: tom e escala do Melody seguem o arquivo (os seletores ficam travados mostrando "do Chord Code"), o tamanho do loop segue `bars`, e o GERAR usa os acordes: notas fortes (tempos 1 e 3, notas longas) caem nas notas do acorde que toca naquele tempo; passagens usam a escala.
5. Mudança no Chord Code não troca a melodia sozinha (regra da família: só GERAR gera). O Melody mostra "acordes novos do Chord Code, aperte GERAR".

## Plano para o Bass Code

1. Copiar os mesmos `Link.h` e `Link.cpp`.
2. Seletor LINK igual ao do Melody. Com LINK ligado, o tom segue `key` e cada nota do baixo gerado segue a raiz (`chords[].root`) ou o baixo (`chords[].bass`) do acorde que está tocando naquele tempo.
3. Opção "Usar o baixo do Chord Code": toca `bassLine` como está, com os timbres e FX do Bass Code.
4. No Chord Code, a camada **ACORDES** tira o baixo do som e do MIDI dele, para o Bass Code assumir o grave sem dobrar.

## MIDI do Chord Code com o baixo separado

Na camada **SEPARADO**, o MIDI exportado sai em formato 1 com duas faixas (`Acordes` no canal 1, `Baixo` no canal 2) e, no MIDI OUT, o baixo vai no canal 2. Assim, na DAW, um instrumento pega os acordes e outro (ou o Bass Code) pega o baixo.
