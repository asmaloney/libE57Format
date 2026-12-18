// libE57Format testing Copyright © 2022 Andy Maloney <asmaloney@gmail.com>
// SPDX-License-Identifier: BSL-1.0

#include <filesystem>

#include "TestData.h"

namespace TestData
{
#ifndef TEST_DATA_PATH
#pragma message( "warning: Test data not found. Some tests will not be run." )
#define TEST_DATA_PATH "DATA_NOT_FOUND"
#endif

   static const std::string sPath( TEST_DATA_PATH );

   const std::string &Path()
   {
      return sPath;
   }

   bool Exists()
   {
      return std::filesystem::exists( TestData::Path() );
   }
}
