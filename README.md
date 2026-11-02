# AthonesBodyMenu

Painel de customização de corpo estilo criação de personagem do ESO, para Skyrim SE/AE (SKSE plugin).
Altura, triângulo Muscular/Large/Thin, cor de pele, marca de corpo e sliders (Torso, Chest, Gut, Waist).
Funciona no corpo vanilla escalando bones do esqueleto.

## Como compilar sem instalar nada (GitHub Actions)
1. Crie conta no github.com e um repositório novo (privado serve).
2. Envie TODOS os arquivos desta pasta, inclusive a pasta oculta `.github`.
3. Aba **Actions**, workflow **Build mod**, **Run workflow**. Espere ~10-20 min.
4. Ao terminar, baixe o artefato **AthonesBodyMenu-MO2** (zip).
5. No MO2: instalar mod a partir de arquivo, escolha o zip.
6. Se o build falhar, copie o erro e envie para o Claude corrigir.

## Requisitos no jogo
- SKSE64 e Address Library for SKSE Plugins, compatíveis com a sua versão do Skyrim.

## Como usar
1. Abra o console e digite `showracemenu`, ou comece um jogo novo.
2. Com o menu de criação aberto, aperte **F8**.
3. Mova os controles. **Back** ou **Create** fecham o painel e devolvem o menu normal.
4. Os valores ficam salvos no save (co-save SKSE). Log em `Documents/My Games/Skyrim Special Edition/SKSE/AthonesBodyMenu.log`.
