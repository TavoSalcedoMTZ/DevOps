#include <cstddef>
#include <string>

#include "arcade/assets.h"
#include "arcade/game.h"
#include "arcade/pilot.h"
#include "test_framework.hpp"

// Pruebas de las reglas del juego. Cada una reproduce un bug reportado por QA
// en el codigo heredado: fallan antes de la correccion y pasan despues.

namespace {

// Juego listo para correr, con la comida lejos del camino de la serpiente.
// La cabeza empieza en (12, 9) mirando a la derecha.
arcade::Game runningGame(arcade::GameConfig config = arcade::GameConfig{}) {
  arcade::Game game(config);
  game.placeFood({0, 0});
  game.start();
  return game;
}

bool foodIsOnSnake(const arcade::Game& game) {
  for (const arcade::Point& cell : game.body()) {
    if (cell == game.food()) {
      return true;
    }
  }
  return false;
}

} // namespace

// QA: "El marcador no cuadra con las comidas que llevo."
TEST_CASE(eating_food_adds_exactly_points_per_food) {
  arcade::Game game = runningGame();
  game.placeFood({13, 9}); // Justo enfrente de la cabeza
  game.step();

  CHECK_EQ(game.foodEaten(), 1);
  CHECK_EQ(game.score(), game.config().pointsPerFood);
}

// QA: "La partida no termina cuando deberia."
TEST_CASE(reaching_food_to_win_ends_in_victory) {
  arcade::GameConfig config;
  config.foodToWin = 1;
  arcade::Game game = runningGame(config);
  game.placeFood({13, 9});
  game.step();

  CHECK(game.state() == arcade::GameState::Victory);
}

// QA: "A veces la comida aparece donde ya esta la serpiente."
// Se juegan partidas completas con el piloto automatico y varias semillas.
TEST_CASE(food_never_spawns_on_the_snake) {
  for (unsigned int seed = 1; seed <= 50; ++seed) {
    arcade::GameConfig config;
    config.seed = seed;
    arcade::Game game(config);
    arcade::AutoPilot pilot;
    game.start();

    for (int tick = 0; tick < 2000 && game.isRunning(); ++tick) {
      pilot.steer(game);
      game.step();
      if (game.state() != arcade::GameState::Victory && foodIsOnSnake(game)) {
        CHECK(!foodIsOnSnake(game));
        return; // Un solo reporte basta para no llenar la salida
      }
    }
  }
}

// Las celdas validas van de 0 a gridWidth-1: salir por la derecha es derrota.
TEST_CASE(leaving_the_board_ends_the_game) {
  arcade::Game game = runningGame();
  const int stepsToLastColumn = game.config().gridWidth - 1 - game.head().x;
  for (int index = 0; index < stepsToLastColumn; ++index) {
    game.step();
  }
  CHECK(game.isRunning());
  CHECK_EQ(game.head().x, game.config().gridWidth - 1);

  game.step(); // Un paso mas sale del tablero
  CHECK(game.state() == arcade::GameState::GameOver);
}

// Un giro de 180 grados se ignora: la serpiente sigue recta y no muere.
TEST_CASE(reversing_direction_is_ignored) {
  arcade::Game game = runningGame();
  const int startX = game.head().x;

  CHECK(!game.requestDirection(arcade::Direction::Left));
  game.step();

  CHECK(game.isRunning());
  CHECK_EQ(game.head().x, startX + 1);
}

// QA: "El juego se cierra solo tras cierta secuencia de movimientos."
// Con largo 5: abajo, izquierda, arriba mete la cabeza en la penultima celda.
TEST_CASE(hitting_own_body_near_the_tail_is_game_over) {
  arcade::GameConfig config;
  config.initialLength = 5;
  arcade::Game game = runningGame(config);

  game.requestDirection(arcade::Direction::Down);
  game.step();
  game.requestDirection(arcade::Direction::Left);
  game.step();
  game.requestDirection(arcade::Direction::Up);
  game.step();

  CHECK(game.state() == arcade::GameState::GameOver);
}

// QA: "Al ejecutar desde la carpeta de build, la fuente pixel no carga."
// CTest define ARCADE_RESCUE_ASSETS y ejecuta la prueba lejos de ./assets.
TEST_CASE(assets_are_found_outside_the_source_folder) {
  const std::string font = arcade::findAsset("fonts/PressStart2P-Regular.ttf");
  const std::string icon = arcade::findAsset("icon.png");

  CHECK(!font.empty());
  CHECK(!icon.empty());
}
