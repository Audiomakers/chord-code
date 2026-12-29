# Chord Code 2.0.0

Plugin de harmonia da Audio Makers desenvolvido em C++20 e JUCE 8.

## Formatos

- Windows x64: VST3 e aplicativo (instalado com atalho na área de trabalho);
- macOS 10.15 ou superior: VST3 e Audio Unit universais (Intel e Apple Silicon);
- macOS universal: Apple Silicon (`arm64`) e Intel (`x86_64`);
- o instalador Windows instala o VST3 em `Common Files/VST3` e o aplicativo em
  `Program Files/Audio Makers/Chord Code`, com atalhos e desinstalador;
- o pacote macOS instala VST3 e AU em `/Library/Audio/Plug-Ins`.

## Recursos principais (2.0)

- loop de 2, 4 ou 8 compassos com até 16 acordes, cada um com início e duração próprios;
- motor por gênero (17 estilos): cada estilo tem caminhos de acordes, ritmo harmônico
  (quantos acordes cabem no loop), transições (ii-V no Jazz, R&B e Neo Soul), groove e swing;
- knobs de níveis fixos: MOVIMENTO, COMPLEXIDADE, TENSÃO, RIQUEZA e HUMANIZAR;
- piano roll com faixa de acordes: arrastar a divisa entre acordes, editar notas, travar,
  trocar só um acorde, dividir, remover, gravar do teclado MIDI;
- inspetor do acorde: forma (Fechado, Aberto, Drop 2, Spread), inversão, oitava e TROCAR POR;
- MIDI OUT para a DAW e SYNC com a timeline do host (posição em ppq);
- camadas Tudo / Acordes / Baixo no play, no MIDI OUT e na exportação;
- exportação e arraste de MIDI e WAV;
- faixa de ajuda embaixo da janela: explica o controle sob o mouse (sem popups);
- histórico, memória antirrepetição e sessões da 1.x migradas;
- licença pelo e-mail da compra, verificada na primeira abertura.

Observação: no Logic, instrumentos AU não mandam MIDI para outras faixas (use o WAV ou o
arraste do MIDI). No Ableton, escolha o Chord Code em "MIDI From" na faixa de destino.

## Licença

Na primeira vez que abre, o Chord Code pede o e-mail da compra e consulta
`POST https://download.chordcode.audiomakers.club/api/license/check`.
O e-mail aprovado fica salvo na pasta de dados do usuário
(`Audio Makers/Chord Code`) e vale para o VST3, o AU e o aplicativo.
Depois disso ele funciona offline e reconfere o acesso sempre que há internet;
só uma resposta `authorized: false` do servidor bloqueia o uso, nunca uma
falha de conexão.

## Créditos

O timbre Piano usa o Upright Piano KW do projeto FreePats (Gonzalo e Roberto),
em domínio público (CC0 1.0). As batidas de referência usam sons do pack
AMKR Formula 30 da Audio Makers.

## Compilação e testes

```bash
cmake -S . -B build-core \
  -DCMAKE_BUILD_TYPE=Release \
  -DCCP_FETCH_JUCE=OFF
cmake --build build-core --config Release --target chordcode_pro_tests
ctest --test-dir build-core -C Release --output-on-failure
```

No Windows, com Visual Studio 2022:

```powershell
cmake -S . -B build-ux -G "Visual Studio 17 2022" -A x64
cmake --build build-ux --config Release --target ChordCodeProInstaller ChordCodePro_Standalone
ctest --test-dir build-ux -C Release --output-on-failure
```

O teste `chordcode_audio_tests` verifica transições sem estalos, caudas de preview,
retorno do destaque dos cards, exportação de 4/8 acordes e restauração do estado.

## Build macOS local

Em um Mac com Xcode e CMake:

```bash
./scripts/build-macos-installer.sh
./scripts/validate-macos-build.sh
```

O build gera:

- `Chord Code.vst3`;
- `Chord Code.component`;
- `Chord Code 2.0.0 macOS.pkg`.

## GitHub Actions

- **Build macOS plugins:** compila e valida automaticamente um build universal
  de teste, sem exigir certificados Apple.
- **Release signed macOS installer:** assina, notariza, aplica o ticket da Apple
  e publica o instalador em uma release privada.

As instruções de certificados e secrets estão em
[`Packaging/macOS/README.md`](Packaging/macOS/README.md).

## Identidade do plugin

- produto: `Chord Code`;
- bundle ID: `com.audiomakers.chordcodepro`;
- manufacturer code: `AuMk`;
- plugin code: `CcPr`;
- categoria: Instrument / Synth.

Certificados Apple, senhas, arquivos `.p12`, builds e instaladores gerados não
devem ser adicionados ao repositório.
