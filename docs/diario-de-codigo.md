# Diário de Código

## 2026-03-04

### Implementado

- Estrutura inicial do projeto (`src/`, `docs/`, `tests/`).
- Aplicação nativa Windows com loop de jogo (`App`).
- Backend de renderização DirectX 11 (`RendererD3D11`).
- Modelo de mundo para condomínio com regras solicitadas:
  - Portaria com dois portões.
  - Área de lazer, piscina e quadra no lado esquerdo.
  - 13 casas no lado esquerdo após quadra.
  - 14 casas no lado direito.
  - Rotatória no final da rua.
- Estado inicial de personagem masculino jogável.

### Testado

- Validação manual da topologia do layout por inspeção de dados.
- Revisão de consistência da contagem de casas (27 total).

### Debugado

- Ajustes nas posições do lado esquerdo para respeitar sequência:
  área de lazer -> piscina -> quadra -> casas.
- Correção de espaçamento entre casas para evitar sobreposição lógica.

### Incrementado

- Documentação técnica inicial (`arquitetura.md`, `plano-tecnico.md`).
- Diretriz formal para registrar evolução contínua neste diário.

### Próximos passos

1. Adicionar renderização geométrica das entidades do layout.
2. Implementar câmera em terceira pessoa estilo jogo social.
3. Introduzir colisões e limites de mapa.

## 2026-03-04 (iteração 2)

### Implementado

- Pipeline 3D em DirectX 11 com:
  - Vertex shader e pixel shader compilados em runtime.
  - Vertex/index buffer de cubo unitário para instanciamento manual.
  - Constant buffer por objeto (`worldViewProj` + cor).
  - Depth buffer para ordenação correta em 3D.
- Renderização visual do condomínio:
  - Chão e rua.
  - Casas de dois andares (base + cobertura).
  - Portaria (dois pilares de portão).
  - Área de lazer, piscina e quadra.
  - Rotatória no final da rua.
- Renderização do personagem masculino com composição simples (corpo + cabeça).

### Testado

- Build `Debug|x64` via MSBuild concluído sem erros.
- Execução do `.exe` validada: processo permaneceu ativo sem fechamento instantâneo.
- Teste de robustez de inicialização: fallback para criação de device sem debug layer.

### Debugado

- Corrigido conflito entre macro `max` da API Windows e `std::max`.
- Corrigido encerramento silencioso na inicialização:
  - fallback de criação de device D3D11.
  - mensagem explícita de erro no `wWinMain` quando init falha.

### Incrementado

- Evolução de base lógica para `vertical slice` visual jogável.
- Atualização do plano técnico com etapa de renderização de malhas primitivas concluída.

## 2026-03-04 (iteração 3)

### Implementado

- Câmera em terceira pessoa estilo jogo social, com comportamento de perseguição:
  - posição atrás e acima do personagem.
  - alvo de câmera à frente do personagem.
  - orientação baseada no `yaw` do personagem.
- Estado do personagem expandido com `yawRadians`.
- Atualização de `yaw` pela direção de movimento (`WASD`) para manter a câmera coerente.

### Testado

- Build `Debug|x64` concluído com sucesso após mudança de câmera.
- Execução validada: janela abriu e processo permaneceu ativo.

### Debugado

- Ajuste de includes matemáticos (`<cmath>`) para garantir compilação de funções trigonométricas.

### Incrementado

- Etapa de câmera em terceira pessoa marcada como concluída no plano técnico.

## 2026-03-04 (iteração 4)

### Implementado

- Colisão básica do personagem com obstáculos do cenário:
  - casas
  - portaria
  - piscina
  - área de lazer
  - quadra de tênis
- Limites de navegação para manter o personagem dentro do condomínio.
- Resolução simples de colisão por eixo (`X` e `Z`) para evitar travamento em diagonal.
- Refinamento de input:
  - normalização de vetor de movimento (remove ganho de velocidade diagonal).
  - atualização consistente do `yaw` do personagem.
- Câmera de terceira pessoa com suavização temporal (interpolação) para movimento mais natural.

### Testado

- Build `Debug|x64` com sucesso após alterações de física/câmera.
- Execução validada: processo ativo, sem encerramento inesperado.

### Debugado

- Erro de link `LNK1168` resolvido ao encerrar instância do executável em execução durante recompilação.

### Incrementado

- Fase 2 atualizada com item de input refinado/rotação concluído.

## 2026-03-04 (iteração 5)

### Implementado

- HUD de debug em tempo real na tela com:
  - FPS atualizado periodicamente
  - posição do personagem (`X`, `Z`)
  - rotação `yaw` do personagem
  - estado da câmera (`3rd-person follow`, suavização ativa)
- Loop de métricas de frame na `App` para cálculo de FPS estável.

### Testado

- Build `Debug|x64` com sucesso.
- Execução validada por 3 segundos com processo ativo e sem encerramento inesperado.

### Debugado

- Ajuste do overlay para renderização consistente em janela Win32 sobre o frame 3D.

### Incrementado

- Item de HUD de debug marcado como concluído no plano técnico.

## 2026-03-04 (iteração 6)

### Implementado

- Pipeline de materiais/texturas no renderer com suporte a UV:
  - vertex buffer com coordenadas de textura
  - pixel shader com amostragem de textura (`Texture2D + SamplerState`)
  - binding de textura por objeto durante o draw
- Sistema de materiais placeholder por categoria:
  - grama, asfalto, parede, telhado, metal, lazer, piscina, quadra, rotatória, roupa e pele
- Geração procedural de texturas placeholder (checker) em memória, sem depender de arquivos externos.
- Rotação visual do personagem aplicada no render de acordo com `yaw`.

### Testado

- Build `Debug|x64` concluído com sucesso.
- Execução validada com processo ativo e renderização estável.

### Debugado

- Ajuste de malha de cubo para 24 vértices (UV por face) e 36 índices para mapeamento correto de texturas.

### Incrementado

- Projeto pronto para substituir materiais placeholder por fotos/texturas reais sem mudança estrutural do pipeline.

## 2026-03-04 (iteração 7)

### Implementado

- Novo esquema de movimentação:
  - `WASD` e setas direcionais para deslocamento.
  - `Espaço` para pulo.
  - rotação horizontal por mouse (`mouse look`) no estilo FPS.
- Movimento agora é relativo à orientação (`yaw`) do personagem.
- Física vertical básica:
  - impulso de pulo.
  - gravidade.
  - detecção de aterrissagem no chão.
- Renderização atualizada para refletir o pulo:
  - personagem sobe/desce visualmente.
  - câmera acompanha a altura do personagem durante o salto.
- HUD atualizado com `Y` e estado `Grounded`.

### Testado

- Build `Debug|x64` compilado com sucesso.
- Execução validada sem encerramento inesperado.

### Debugado

- Ajuste do fluxo de entrada para combinar teclado e mouse sem quebrar o loop principal.

### Incrementado

- Base de controle do personagem pronta para evoluir para corrida, agachamento e mira.

## 2026-03-04 (iteração 8)

### Implementado

- Recalibracao de escala global (1 unidade = 1 metro) para elementos do condominio.
- Rua principal ajustada para 300m.
- Personagem ajustado para 1,5m de altura total.
- Quadra de tenis ajustada para tamanho padrao (10,97m x 23,77m).
- Casas ampliadas com base de 250m2 por piso (20m x 12,5m), totalizando 500m2 em 2 andares.
- Layout de posicionamento atualizado para comportar novas dimensoes sem sobreposicao.

### Testado

- Build `Debug|x64` concluido com sucesso.
- Execucao validada com processo ativo e sem falhas.

### Debugado

- Ajuste de colisao para manter consistencia com a nova escala de personagem e casas.

### Incrementado

- Base pronta para refinamento fino com medidas reais capturadas por fotos/referencia de campo.
