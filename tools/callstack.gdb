# Call stack across both subsystems: mouse drop (TV2) -> engine (TV1) -> turn state (TV2) -> effect and HP (TV1).
#   gdb -batch -x tools/callstack.gdb --args build/debug/bin/game_tests.exe "-tc=BattleInputController drop on enemy plays card"
set pagination off
set print frame-arguments none
set print address off
break game::core::Combatant::takeDamage
run
backtrace 12
kill
quit
