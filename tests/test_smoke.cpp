#include "arcade/game.h"
#include "test_framework.hpp"

// Pruebas iniciales del proyecto: configuracion por defecto y arranque.
// Las reglas del juego y los bugs reportados por QA estan en test_rules.cpp.
// CTest ejecuta todas en cada build y en el CI.

TEST_CASE(default_config_is_valid) {
  arcade::GameConfig config;
  CHECK(config.isValid());
  CHECK_EQ(config.gridWidth, 24);
  CHECK_EQ(config.gridHeight, 18);
}

TEST_CASE(game_starts_in_ready_state) {
  arcade::Game game{};
  CHECK(game.state() == arcade::GameState::Ready);
  CHECK(game.start());
  CHECK(game.isRunning());
}
