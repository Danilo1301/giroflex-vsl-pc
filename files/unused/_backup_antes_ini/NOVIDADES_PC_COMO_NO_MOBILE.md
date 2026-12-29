# Novidades do PC (paridade com o mobile)

Arquivos novos: `MobileImport.cpp/.h`, `CoronaTextures.h` (ja adicionados no .vcxproj).

## 1. Busca de LED por ID inicial (igual ao mobile)
Janela do grupo > Lightbar settings:
- **ID inicial do lightbar-led**: o ponto N procura `lightbar-led-(N + ID)`.
  Ex.: frente = lightbar-led-1 a 9 -> grupo de 9 pontos, ID 1.
       tras  = lightbar-led-10 a 20 -> grupo de 11 pontos, ID 10.
- **Usar LEDs normais (led-N)** + **ID inicial do led-N**. Os dois modos podem ficar ligados juntos.
- Varios grupos podem controlar o mesmo LED (se qualquer um acender, o LED acende).
- Padrao continua 1: configs antigas nao mudam.
JSON: `lightbarSettings.startIndex`, `useNormalLeds`, `normal_prefix`, `normalStartIndex`.

## 2. Cor do LED
- Grupo: **cor do LED aceso 1 / 2 / 3** (esquerda / direita / meio) + **apagado**.
  Configs antigas (uma cor so): as cores 2 e 3 herdam a 1.
- Ponto: **Cor individual do LED (aceso/apagado)** (campos `useCustomEnabledColor`, `enabledColor`, `disabledColor`).
  No mobile = `customLedColor_on/off`.
- Pattern multicor: `ledColor` por luz (ver item 4).
Prioridade: grupo < pattern < individual do ponto.

## 3. Ponto branco (small white corona) - varios pontos por luz
- Grupo: **cor do ponto branco** (`smallWhiteCoronaColor`, padrao branco).
- Ponto > **Pontos brancos (editar)** (igual ao "editar pontos" do mobile):
  cor individual, tamanho individual, **quantidade**, orientacao (horizontal/vertical/frontal), distancia,
  **rotacao Z e X**, **linhas** + espacamento, **inclinacao** (nenhuma/frontal/lados) + distancia,
  **ponto selecionado + mover** (ajuste manual de cada ponto branco),
  **padronizar** (copia o layout para outras luzes do grupo, com inverter X/Y) e
  **sincronizar com outros grupos**.
  Total de pontos brancos da luz = quantidade x linhas. Mudar o layout regenera a grade (apaga o ajuste manual, como no mobile).
  JSON: `useCustomWhiteCoronaColor`, `customWhiteCoronaColor`, `whiteCoronaScale`, `whiteCoronaCount`, `whiteAxis`, `whiteDistance`,
  `whiteRotation`, `whiteRotationX`, `whiteLineCount`, `whiteLineSpacing`, `whiteLineInclination`, `whiteLineInclinationDist`, `whiteCoronaOffsets`.
Prioridade da cor: grupo < individual do ponto < pattern (`whiteCoronaColor` com alpha > 0).

## 4. Patterns multicor
Formato do mobile / giroflex-pattern-editor, por step:
`useCustomLedColor` + `ledColors[i] = { coronaColor, ledColor, whiteCoronaColor }`.
- Patterns antigos do PC (so `data` 0/1) continuam funcionando e sao salvos iguais.
- Patterns antigos do mobile (`useCustomColor`/`customColor` globais por step) sao convertidos sozinhos.
- Cores aceitas: `{r,g,b,a}` (sem `a` = opaco), `[r,g,b]`, `"#RRGGBB"`.
- Alpha 0 na cor da corona = luz desligada (igual ao mobile).
- So grava `ledColors` quando o pattern e multicor.
ATENCAO: o mobile grava `ledColors` (azul padrao) em todo step, mas so vale se `useCustomLedColor` = true.

## 5. Ler o JSON do mobile no PC
Coloque `<modelId>.json` do mobile (`vehicles/596.json`) em `data/vehicles/`.
Na proxima vez que o jogo abrir, ele e convertido para `data/vehicles/596/lightgroups/*.json` e o arquivo vira `596.json.importado`.
Se o veiculo ja tem pasta no PC, o arquivo do mobile e ignorado (nao duplica). Patterns: copie os `.json` para `data/patterns/`.
Convertido: posicao, raio, cores, distancia/curva, patterns (7000 ms cada), LEDs, ponto branco, flare, direcao, texturas, rotator.
Aproximado: sombra (no mobile e por grupo, no PC por ponto) e luz no ambiente (mobile `renderPointLight` ~ PC `reflect`).
Nao existe no PC (ignorado): `nearClip`, `rotate` do grupo (girar posicoes), texturas custom 10-30 (vira 9).

## 6. Velocidade de mover pontos/grupos
Settings > **Velocidade de mover pontos/grupos** (0.1 a 10, padrao 1). Multiplica a velocidade do editor de posicao.
Salvo em `settings.json` (`move_lights_speed`).

## 7. Direcao das luzes
- **Lados** (SIDES) no grupo; alcance em Settings (`side_lights_visible_range`, padrao 80 graus, fade de 10).
- **Direcao individual por ponto** (Frente / Tras / Lados; "Usar a do grupo" = padrao). JSON `customDirection`.

## 8. Texturas de corona (IDs iguais ao mobile)
Tipo da corona e do ponto branco agora sao escolhidos pelo **ID**:
0 coronastar, 1 coronastar, 2 coronamoon, 3 coronareflect, 4 coronaheadlightline, 9 coronaringb (5 a 8: nomes do jogo).
O valor salvo e o mesmo numero de antes: configs antigas nao mudam. IDs do mobile acima de 9 viram 9.

## 9. Rotator (corona acompanha o giro)
Ponto > Rotate Object:
- **Objeto que gira** (`rotateObject.object`; vazio = usa o objeto do ponto, como antes).
- **Ajuste da direcao** (`directionFix`, radianos), **modo** continuo / vai-e-volta + **angulo maximo**.
A corona (e o ponto branco) so aparece quando o objeto esta virado para a camera, igual ao mobile. Tudo e salvo no JSON.
Obs.: a velocidade de giro do PC continua sendo por frame (como antes); a do mobile e por tempo, entao ajuste a velocidade ao importar.

## Nao testado no jogo
A logica de JSON (patterns, conversao do mobile, ID de LED, layout do ponto branco) foi testada fora do jogo.
Render, janelas e rotator precisam ser compilados e testados no GTA SA.

## Build pelo VS Code
1. Instale o Visual Studio 2022 (ou Build Tools) com "Desenvolvimento para desktop com C++" (inclui x86).
2. Defina `PLUGIN_SDK_DIR` (plugin-sdk ja compilado, com `output\lib\plugin.lib` e `plugin_d.lib`). Opcional: `GTA_SA_DIR`.
3. Abra a pasta do projeto no VS Code e use Ctrl+Shift+B (Build Release). Ou no terminal: `build.bat Release`.
- VS 2019: `build.bat Release Build v142`.
- Sem `GTA_SA_DIR`, o `.asi` sai em `build\out\`. Com `GTA_SA_DIR`, vai para `modloader\Vehicle Siren Lights\`.
- Reabra o VS Code depois de criar variaveis de ambiente novas.
