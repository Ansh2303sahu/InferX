# ADR 001: Use C++23

Status: accepted.

C++23 allows `std::expected` for explicit recoverable errors while retaining modern concurrency and view types. The code avoids relying on unevenly implemented library features where portability would suffer. CI tests both GCC and Clang.
