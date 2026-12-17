// | -------------------------------
#pragma once
// | -------------------------------
#include <cstdlib>
#include <memory>
#include <string>
#include <typeindex>
#if defined(__GNUG__)
#include <cxxabi.h>
#endif
// | -------------------------------

namespace ENG
{
  /**
   * @brief Readable name of a type, for logs and debug tools.
   *
   * On GCC / Clang the mangled name of `typeid` is demangled ("APP::IStats" instead of
   * "N3APP6IStatsE"); elsewhere (MSVC already gives "class APP::IStats") it is returned as is.
   *
   * @param[in] type Type to name.
   * @return Name of the type.
   */
  inline std::string TypeName(std::type_index type)
  {
#if defined(__GNUG__)
    int status = 0;
    std::unique_ptr<char, void (*)(void*)> name(
      abi::__cxa_demangle(type.name(), nullptr, nullptr, &status), std::free);
    if (status == 0 && name)
      return name.get();
#endif
    return type.name();
  }
}
