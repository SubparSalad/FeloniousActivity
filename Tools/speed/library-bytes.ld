/* Puts one function of the C++ library in a place of its own, so that StepCounter.cpp can
   tell its steps from the game's. It moves a list of bytes that has outgrown its memory.
   Up to g++ 14 the library asked for that in one go, and from g++ 15 on it moves them one at
   a time, which made the save look a third slower without a line of the game changing. */
SECTIONS
{
  .text.library_bytes :
  {
    library_bytes_begin = .;
    *(.text._ZSt16__do_uninit_copyISt13move_iteratorIPhE*)
    library_bytes_end = .;
  }
}
INSERT BEFORE .text;
