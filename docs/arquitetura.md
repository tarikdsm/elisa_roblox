# Arquitetura

## 1. Objetivos de engenharia

- Executável nativo Windows (`.exe`), sem runtime de engine externa obrigatória.
- Aceleração 3D por hardware com Direct3D 11.
- Código limpo, modular e preparado para crescimento.
- Documentação de decisões, estado e evolução.

## 2. Organização por módulos

- `App`: ciclo de vida, janela Win32, loop principal e input.
- `RendererD3D11`: criação de dispositivo, swap chain e pipeline base.
- `CondominioLayout`: geração do mapa lógico (casas, áreas especiais, portões e rotatória).
- `Scene`: estado do mundo e personagem.

## 3. Padrões adotados

- `RAII` com `ComPtr` para recursos COM/DirectX.
- Separação clara entre inicialização, atualização e renderização.
- Responsabilidade única por classe/módulo.
- Constantes de mundo centralizadas (`WorldConfig`).

## 4. Modelo inicial de mundo

Sistema de coordenadas cartesiano no plano XZ:

- Eixo `Z`: extensão da rua.
- Eixo `X`: largura lateral.
- Lado esquerdo (X negativo): lazer/piscina/quadra + 13 casas.
- Lado direito (X positivo): 14 casas.
- Entrada em `Z` inicial com portaria de dois portões.
- Rotatória no final (`Z` final).

## 5. Qualidade e evolução

- Teste lógico de layout em `tests/LayoutTests.cpp`.
- Diário técnico obrigatório em `docs/diario-de-codigo.md`.
- Roadmap incremental:
  - Fase 1: fundação nativa + layout lógico.
  - Fase 2: renderização de primitivas 3D e câmera orbital.
  - Fase 3: personagem com animação básica e colisão.
  - Fase 4: materiais, iluminação, áudio e UX.
