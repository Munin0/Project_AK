// | -------------------------------
#include "Engine/Services/CSVManager.hpp"
// | -------------------------------
#include "Engine/Utils/Log.hpp"
#include "Engine/Utils/Path.hpp"
// | -------------------------------
#include "Engine/Extern/rapidcsv.h"
// | -------------------------------
#include <cstddef>
#include <exception>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
// | -------------------------------

namespace ENG
{
  void CSVManager::Clear()
  {
    m_csv.clear();
  }

  bool CSVManager::Load(const std::string& path, const std::string& key, int colID, int rowID)
  {
    if(m_csv.contains(key))
    {
      return false;
    }
    auto p = Path::Get().AssetsPath / path;

    try
    {
      m_csv[key] = std::make_unique<rapidcsv::Document>(p.string(),rapidcsv::LabelParams(colID, rowID));
      return true;
    }
    catch (const std::exception& e)
    {
      LOG_ERROR(" | << CSV not loaded [" + key + "] " + p.string() + ": " + e.what());
      return false;
    }
  }

  rapidcsv::Document* CSVManager::GetDoc(const std::string& key)
  {
    auto it = m_csv.find(key);
    if (it == m_csv.end())
    {
      LOG_ERROR(" | << CSV not found >GetDoc(): " + key);
      return nullptr;
    }
    return it->second.get();

  }

  std::string CSVManager::GetText(const std::string& language, const std::string& dialog, const std::string& key)
  {
    auto csv = GetDoc(key);
    if (!csv)
    {
      return "##ERROR##";
    }
    try
    {
      return csv->GetCell<std::string>(language, dialog);
    }
    catch (const std::exception&)
    {
      LOG_ERROR(" | << Text not found, CSV '" + key + "': " + dialog + " / " + language);
      return "##ERROR##";
    }
  }

  std::vector<std::string> CSVManager::GetRangeText(const std::string& language, const std::string& from, const std::string& where, const std::string& key)
  {
    std::vector<std::string> dialogs;
    auto csv = GetDoc(key);
    if (!csv)
      return dialogs;

    try
    {
      // GetRowIdx does not throw: it returns -1 for an unknown label.
      const int fromIndx = csv->GetRowIdx(from);
      const int whereIndx = csv->GetRowIdx(where);
      if(fromIndx < 0 || whereIndx < 0 || whereIndx < fromIndx)
      {
        throw std::invalid_argument("invalid range");
      }
      dialogs.reserve(static_cast<size_t>(whereIndx - fromIndx + 1));

      for (int i = fromIndx; i <= whereIndx; ++i)
        dialogs.push_back(csv->GetCell<std::string>(language, static_cast<size_t>(i)));
    }
    catch (const std::exception& e)
    {
      // Unknown label or language: return nothing rather than a half-filled range.
      LOG_ERROR(" | << Range invalid, CSV '" + key + "': " + from + " -> " + where + " (" + e.what() + ")");
      dialogs.clear();
    }
    return dialogs;
  }


}
