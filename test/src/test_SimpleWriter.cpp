// libE57Format testing Copyright © 2022 Andy Maloney <asmaloney@gmail.com>
// SPDX-License-Identifier: BSL-1.0

#define _USE_MATH_DEFINES
#include <cmath>

#include <array>

#include "gtest/gtest.h"

#include "E57SimpleWriter.h"

#include "Helpers.h"
#include "RandomNum.h"

namespace
{
   constexpr uint8_t cNumAxes = 3;
   constexpr uint8_t cNumCubeFaces = 6;

   using Point = std::array<float, cNumAxes>;
   using Cube = std::array<Point, 8>;

   constexpr auto cCubeCorners =
      Cube{ Point{ -0.5f, -0.5f, -0.5f }, { 0.5f, -0.5f, -0.5f }, { 0.5f, 0.5f, -0.5f },
            Point{ -0.5f, 0.5f, -0.5f },  { -0.5f, 0.5f, 0.5f },  { 0.5f, 0.5f, 0.5f },
            Point{ 0.5f, -0.5f, 0.5f },   { -0.5f, -0.5f, 0.5f } };

   constexpr auto cIndexSequence = std::make_index_sequence<3>{};

   template <class T, size_t... Is, size_t N>
   constexpr std::array<T, N> multiply( std::array<T, N> const &src, std::index_sequence<Is...>,
                                        T const &mul )
   {
      return std::array<T, N>{ { ( src[Is] * mul )... } };
   }

   // Call a function for each of the corner points for a cube centred on the origin, sized using
   // cubeSize.
   void generateCubeCornerPoints( float inCubeSize,
                                  const std::function<void( const Point &inPoint )> &lambda )
   {
      for ( const auto &point : cCubeCorners )
      {
         const auto cSized = multiply( point, cIndexSequence, inCubeSize );
         lambda( cSized );
      }
   }

   // Create "inPointsPerFace" pseudo-random points per face for a cube centred on the origin,
   // sized using cubeSize, and call a function for each of them.
   // This gives us a cube with non-uniform points which can be useful for testing.
   // (Note that we set a seed in each test so the results will always be the same pseudo-random
   // points.)
   void generateCubePoints(
      float inCubeSize, uint16_t inPointsPerFace,
      const std::function<void( uint8_t inFace, const Point &inPoint )> &lambda )
   {
      Point point;

      const auto cHalfSize = inCubeSize / 2.0f;

      for ( uint8_t face = 0; face < cNumCubeFaces; ++face )
      {
         const uint8_t axis = face % cNumAxes;

         for ( uint16_t i = 0; i < inPointsPerFace; ++i )
         {
            point[axis] = ( face > 2 ) ? cHalfSize : -cHalfSize;
            point[( axis + 1 ) % cNumAxes] = Random::num() * inCubeSize - cHalfSize;
            point[( axis + 2 ) % cNumAxes] = Random::num() * inCubeSize - cHalfSize;

            lambda( face, point );
         }
      }
   }

   // Set the header to indicate we are using coloured cartesian points.
   // Just used to avoid a bunch of repetition.
   inline void setUsingColouredCartesianPoints( e57::Data3D &ioHeader )
   {
      ioHeader.pointFields.cartesianFieldsEnabled = true;

      ioHeader.pointFields.colourFieldsEnabled = true;

      ioHeader.colorLimits.colorRedMaximum = 255;
      ioHeader.colorLimits.colorGreenMaximum = 255;
      ioHeader.colorLimits.colorBlueMaximum = 255;
   }

   // Fill in a point and its colour given an index, which face it is on, and the data.
   template <std::floating_point T>
   inline void fillColouredCartesianPoint( e57::Data3DPointsData_t<T> &ioPointsData,
                                           int64_t inIndex, uint8_t inFace, const Point &inPoint )
   {
      ioPointsData.cartesianX[inIndex] = inPoint[0];
      ioPointsData.cartesianY[inIndex] = inPoint[1];
      ioPointsData.cartesianZ[inIndex] = inPoint[2];

      switch ( inFace )
      {
         case 0:
         case 3:
         {
            ioPointsData.colorRed[inIndex] = 0;
            ioPointsData.colorGreen[inIndex] = 0;
            ioPointsData.colorBlue[inIndex] = 255;
            break;
         }
         case 1:
         case 4:
         {
            ioPointsData.colorRed[inIndex] = 0;
            ioPointsData.colorGreen[inIndex] = 255;
            ioPointsData.colorBlue[inIndex] = 0;
            break;
         }
         case 2:
         case 5:
         {
            ioPointsData.colorRed[inIndex] = 255;
            ioPointsData.colorGreen[inIndex] = 0;
            ioPointsData.colorBlue[inIndex] = 0;
            break;
         }
      }
   }
}

TEST( SimpleWriter, PathError )
{
   e57::WriterOptions options;
   options.guid = "File GUID";

   E57_ASSERT_THROW( e57::Writer( "./no-path/empty.e57", options ) );
}

TEST( SimpleWriter, Empty )
{
   e57::WriterOptions options;
   options.guid = "Empty File GUID";

   E57_ASSERT_NO_THROW( e57::Writer writer( "./write-tests/empty.e57", options ) );
}

TEST( SimpleWriter, ZeroPoints )
{
   e57::WriterOptions options;
   options.guid = "Zero Points GUID";

   e57::Writer *writer = nullptr;

   E57_ASSERT_NO_THROW( writer = new e57::Writer( "./write-tests/ZeroPoints.e57", options ) );

   constexpr uint16_t cNumPoints = 0;

   e57::Data3D header;
   header.guid = "Zero Points Header GUID";
   header.pointCount = cNumPoints;

   // For a valid file, we need to specify cartesian or spherical.
   header.pointFields.cartesianFieldsEnabled = true;

   e57::Data3DPointsDouble pointsData( header );

   E57_ASSERT_NO_THROW( writer->WriteData3DData( header, pointsData ) );

   delete writer;
}

TEST( SimpleWriter, InvalidData3DValueCartesian )
{
   e57::WriterOptions options;
   options.guid = "Invalid Data3D Value Cartesian GUID";

   e57::Writer *writer = nullptr;

   E57_ASSERT_NO_THROW(
      writer = new e57::Writer( "./write-tests/InvalidData3DValueCartesian.e57", options ) );

   constexpr uint16_t cNumPoints = 1;

   e57::Data3D header;
   header.guid = "Invalid Data3D Value Cartesian Header GUID";
   header.pointCount = cNumPoints;
   header.pointFields.cartesianFieldsEnabled = true;
   header.pointFields.pointRangeNodeType = e57::NumericalNodeType::ScaledInteger;

   // since we are requesting a scaled int, leaving pointRangeScale as 0.0 should throw an exception

   e57::Data3DPointsDouble pointsData( header );

   E57_ASSERT_THROW( writer->WriteData3DData( header, pointsData ) );

   delete writer;
}

TEST( SimpleWriter, SphericalInvalidData3DValue )
{
   e57::WriterOptions options;
   options.guid = "Spherical Invalid Data3D Value GUID";

   e57::Writer *writer = nullptr;

   E57_ASSERT_NO_THROW(
      writer = new e57::Writer( "./write-tests/SphericalInvalidData3DValue.e57", options ) );

   constexpr uint16_t cNumPoints = 1;

   e57::Data3D header;
   header.guid = "Spherical Invalid Data3D Value Header GUID";
   header.pointCount = cNumPoints;
   header.pointFields.sphericalFieldsEnabled = true;
   header.pointFields.angleNodeType = e57::NumericalNodeType::ScaledInteger;

   // since we are requesting a scaled int, leaving angleScale as 0.0 should throw an exception

   e57::Data3DPointsDouble pointsData( header );

   E57_ASSERT_THROW( writer->WriteData3DData( header, pointsData ) );

   delete writer;
}

// Checks that we throw exceptions when the spherical data is out of range
TEST( SimpleWriter, SphericalOutOfRange )
{
   e57::WriterOptions options;
   options.guid = "Spherical Out Of Range GUID";

   e57::Writer *writer = nullptr;

   E57_ASSERT_NO_THROW( writer =
                           new e57::Writer( "./write-tests/SphericalOutOfRange.e57", options ) );

   constexpr uint16_t cNumPoints = 1;

   e57::Data3D header;
   header.guid = "Spherical Out Of Range Header GUID";
   header.pointCount = cNumPoints;
   header.pointFields.sphericalFieldsEnabled = true;

   header.sphericalBounds.rangeMinimum = 1.0;
   header.sphericalBounds.rangeMaximum = 1.0;
   header.sphericalBounds.elevationMinimum = 1.0;
   header.sphericalBounds.elevationMaximum = 1.0;
   header.sphericalBounds.azimuthStart = 1.0;
   header.sphericalBounds.azimuthEnd = 1.0;

   e57::Data3DPointsDouble pointsData( header );
   pointsData.sphericalRange[0] = 0.0;
   pointsData.sphericalElevation[0] = 0.0;
   pointsData.sphericalAzimuth[0] = 0.0;

   // Throw on range max < min
   header.sphericalBounds.rangeMaximum = 0.5;
   E57_ASSERT_THROW( writer->WriteData3DData( header, pointsData ) );

   // Throw on elevation out of range
   header.sphericalBounds.rangeMaximum = 1.0;
   header.sphericalBounds.elevationMinimum = -2 * M_PI;
   E57_ASSERT_THROW( writer->WriteData3DData( header, pointsData ) );

   // Throw on azimuth out of range
   header.sphericalBounds.elevationMinimum = 1.0;
   header.sphericalBounds.azimuthEnd = 2 * M_PI;
   E57_ASSERT_THROW( writer->WriteData3DData( header, pointsData ) );

   delete writer;
}

// Checks that we throw exceptions when the spherical data is out of range
// Same as previous test, but using the NewData3D() writing style
TEST( SimpleWriter, SphericalOutOfRangeNewData3D )
{
   e57::WriterOptions options;
   options.guid = "Spherical Out Of Range NewData3D GUID";

   e57::Writer *writer = nullptr;

   E57_ASSERT_NO_THROW(
      writer = new e57::Writer( "./write-tests/SphericalOutOfRangeNewData3D.e57", options ) );

   constexpr uint16_t cNumPoints = 1;

   e57::Data3D header;
   header.guid = "Spherical Out Of Range NewData3D Header GUID";
   header.pointCount = cNumPoints;
   header.pointFields.sphericalFieldsEnabled = true;

   header.sphericalBounds.rangeMinimum = 1.0;
   header.sphericalBounds.rangeMaximum = 1.0;
   header.sphericalBounds.elevationMinimum = 1.0;
   header.sphericalBounds.elevationMaximum = 1.0;
   header.sphericalBounds.azimuthStart = 1.0;
   header.sphericalBounds.azimuthEnd = 1.0;

   e57::Data3DPointsDouble pointsData( header );
   pointsData.sphericalRange[0] = 0.0;
   pointsData.sphericalElevation[0] = 0.0;
   pointsData.sphericalAzimuth[0] = 0.0;

   // Throw on range max < min
   header.sphericalBounds.rangeMaximum = 0.5;
   E57_ASSERT_THROW( writer->NewData3D( header ); );

   // Throw on elevation out of range
   header.sphericalBounds.rangeMaximum = 1.0;
   header.sphericalBounds.elevationMinimum = -2 * M_PI;
   E57_ASSERT_THROW( writer->NewData3D( header ); );

   // Throw on azimuth out of range
   header.sphericalBounds.elevationMinimum = 1.0;
   header.sphericalBounds.azimuthEnd = 2 * M_PI;
   E57_ASSERT_THROW( writer->NewData3D( header ); );

   delete writer;
}

// Write a coloured cube of points using doubles.
TEST( SimpleWriter, ColouredCubeDouble )
{
   Random::seed( 42 );

   e57::WriterOptions options;
   options.guid = "Coloured Cube File GUID";

   e57::Writer *writer = nullptr;

   E57_ASSERT_NO_THROW( writer =
                           new e57::Writer( "./write-tests/ColouredCubeDouble.e57", options ) );

   constexpr uint16_t cNumPointsPerFace = 1280;
   constexpr uint16_t cNumPoints = cNumPointsPerFace * cNumCubeFaces;

   e57::Data3D header;
   header.guid = "Coloured Cube Double Scan Header GUID";
   header.description = "libE57Format test: cube of coloured points using doubles";
   header.pointCount = cNumPoints;

   setUsingColouredCartesianPoints( header );

   e57::Data3DPointsDouble pointsData( header );

   int64_t i = 0;
   auto writePointLambda = [&]( uint8_t inFace, const Point &inPoint ) {
      ASSERT_LE( i, cNumPoints );

      fillColouredCartesianPoint( pointsData, i, inFace, inPoint );

      ++i;
   };

   generateCubePoints( 1.0, cNumPointsPerFace, writePointLambda );

   writer->WriteData3DData( header, pointsData );

   delete writer;
}

// Write a coloured cube of points using floats.
TEST( SimpleWriter, ColouredCubeFloat )
{
   Random::seed( 42 );

   e57::WriterOptions options;
   options.guid = "Coloured Cube File GUID";

   e57::Writer *writer = nullptr;

   E57_ASSERT_NO_THROW( writer =
                           new e57::Writer( "./write-tests/ColouredCubeFloat.e57", options ) );

   constexpr uint16_t cNumPointsPerFace = 1280;
   constexpr uint16_t cNumPoints = cNumPointsPerFace * cNumCubeFaces;

   e57::Data3D header;
   header.guid = "Coloured Cube Float Scan Header GUID";
   header.description = "libE57Format test: cube of coloured points using floats";
   header.pointCount = cNumPoints;

   setUsingColouredCartesianPoints( header );

   e57::Data3DPointsFloat pointsData( header );

   int64_t i = 0;
   auto writePointLambda = [&]( uint8_t inFace, const Point &inPoint ) {
      ASSERT_LE( i, cNumPoints );

      fillColouredCartesianPoint( pointsData, i, inFace, inPoint );

      ++i;
   };

   generateCubePoints( 1.0, cNumPointsPerFace, writePointLambda );

   writer->WriteData3DData( header, pointsData );

   delete writer;
}

// Write a cube of points using scaled ints.
TEST( SimpleWriter, ColouredCubeScaledInt )
{
   Random::seed( 42 );

   e57::WriterOptions options;
   options.guid = "Coloured Cube Scaled Int File GUID";

   e57::Writer *writer = nullptr;

   E57_ASSERT_NO_THROW( writer =
                           new e57::Writer( "./write-tests/ColouredCubeScaledInt.e57", options ) );

   constexpr uint16_t cNumPointsPerFace = 1280;
   constexpr uint16_t cNumPoints = cNumPointsPerFace * cNumCubeFaces;

   e57::Data3D header;
   header.guid = "Cube Scaled Int Scan Header GUID";
   header.description = "libE57Format test: cube of coloured points using scaled integers";
   header.pointCount = cNumPoints;

   header.pointFields.pointRangeNodeType = e57::NumericalNodeType::ScaledInteger;
   header.pointFields.pointRangeScale = 0.001;

   setUsingColouredCartesianPoints( header );

   e57::Data3DPointsDouble pointsData( header );

   int64_t i = 0;
   auto writePointLambda = [&]( uint8_t inFace, const Point &inPoint ) {
      ASSERT_LE( i, cNumPoints );

      fillColouredCartesianPoint( pointsData, i, inFace, inPoint );

      ++i;
   };

   generateCubePoints( 1.0, cNumPointsPerFace, writePointLambda );

   writer->WriteData3DData( header, pointsData );

   delete writer;
}

TEST( SimpleWriter, MultipleScans )
{
   e57::WriterOptions options;
   options.guid = "Multiple Scans File GUID";

   e57::Writer *writer = nullptr;

   E57_ASSERT_NO_THROW( writer = new e57::Writer( "./write-tests/MultipleScans.e57", options ) );

   constexpr int cNumPoints = 8;

   e57::Data3D header;
   header.pointCount = cNumPoints;
   header.pointFields.cartesianFieldsEnabled = true;

   e57::Data3DPointsFloat pointsData( header );

   // scan 1
   header.guid = "Multiple Scans Scan 1 Header GUID";

   int64_t i = 0;
   auto writePointLambda = [&]( const Point &point ) {
      pointsData.cartesianX[i] = point[0];
      pointsData.cartesianY[i] = point[1];
      pointsData.cartesianZ[i] = point[2];
      ++i;
   };

   generateCubeCornerPoints( 1.0, writePointLambda );

   writer->WriteData3DData( header, pointsData );

   // scan 2
   header.guid = "Multiple Scans Scan 2 Header GUID";

   i = 0;
   generateCubeCornerPoints( 0.5, writePointLambda );

   writer->WriteData3DData( header, pointsData );

   delete writer;
}

// https://github.com/asmaloney/libE57Format/issues/26
TEST( SimpleWriter, ChineseFileName )
{
   e57::WriterOptions options;
   options.guid = "Chinese File Name File GUID";

   E57_ASSERT_NO_THROW( e57::Writer writer( "./write-tests/测试点云.e57", options ) );
}

// https://github.com/asmaloney/libE57Format/issues/69
TEST( SimpleWriter, WriteUmlautFileName )
{
   e57::WriterOptions options;
   options.guid = "Umlaut File Name File GUID";

   E57_ASSERT_NO_THROW( e57::Writer writer( "./write-tests/test filename äöü.e57", options ) );
}

TEST( SimpleWriter, CartesianPoints )
{
   e57::WriterOptions options;
   options.guid = "Cartesian Points File GUID";

   e57::Writer *writer = nullptr;

   E57_ASSERT_NO_THROW( writer =
                           new e57::Writer( "./write-tests/CartesianPoints-1025.e57", options ) );

   constexpr int64_t cNumPoints = 1025;

   e57::Data3D header;
   header.guid = "Cartesian Points Header GUID";
   header.pointCount = cNumPoints;
   header.pointFields.cartesianFieldsEnabled = true;

   e57::Data3DPointsFloat pointsData( header );

   for ( int64_t i = 0; i < cNumPoints; ++i )
   {
      auto floati = static_cast<float>( i );
      pointsData.cartesianX[i] = floati;
      pointsData.cartesianY[i] = floati;
      pointsData.cartesianZ[i] = floati;
   }

   writer->WriteData3DData( header, pointsData );

   // Check that the cartesian bounds were filled in properly
   EXPECT_EQ( header.cartesianBounds.xMinimum, 0 );
   EXPECT_EQ( header.cartesianBounds.xMaximum, cNumPoints - 1 );
   EXPECT_EQ( header.cartesianBounds.yMinimum, 0 );
   EXPECT_EQ( header.cartesianBounds.yMaximum, cNumPoints - 1 );
   EXPECT_EQ( header.cartesianBounds.zMinimum, 0 );
   EXPECT_EQ( header.cartesianBounds.zMaximum, cNumPoints - 1 );

   delete writer;
}

// Test writing coloured cartesian points
TEST( SimpleWriter, ColouredCartesianPoints )
{
   e57::WriterOptions options;
   options.guid = "Coloured Cartesian Points File GUID";

   e57::Writer *writer = nullptr;

   E57_ASSERT_NO_THROW(
      writer = new e57::Writer( "./write-tests/ColouredCartesianPoints-1025.e57", options ) );

   constexpr int64_t cNumPoints = 1025;

   e57::Data3D header;
   header.guid = "Coloured Cartesian Points Header GUID";
   header.pointCount = cNumPoints;

   setUsingColouredCartesianPoints( header );

   e57::Data3DPointsFloat pointsData( header );

   for ( int64_t i = 0; i < cNumPoints; ++i )
   {
      auto floati = static_cast<float>( i );
      pointsData.cartesianX[i] = floati;
      pointsData.cartesianY[i] = floati;
      pointsData.cartesianZ[i] = floati;

      pointsData.colorRed[i] = 0;
      pointsData.colorGreen[i] = 0;
      pointsData.colorBlue[i] = 255;
   }

   writer->WriteData3DData( header, pointsData );

   delete writer;
}

// Test writing coloured cartesian points
// Same as previous test, but using the NewData3D() writing style
TEST( SimpleWriter, ColouredCartesianPointsNewData3D )
{
   e57::WriterOptions options;
   options.guid = "Coloured Cartesian Points NewData3D File GUID";

   e57::Writer *writer = nullptr;

   E57_ASSERT_NO_THROW( writer = new e57::Writer(
                           "./write-tests/ColouredCartesianPointsNewData3D-1025.e57", options ) );

   constexpr int64_t cNumPoints = 1025;

   e57::Data3D header;
   header.guid = "Coloured Cartesian Points NewData3D Header GUID";
   header.pointCount = cNumPoints;

   setUsingColouredCartesianPoints( header );

   e57::Data3DPointsFloat pointsData( header );

   for ( int64_t i = 0; i < cNumPoints; ++i )
   {
      auto floati = static_cast<float>( i );
      pointsData.cartesianX[i] = floati;
      pointsData.cartesianY[i] = floati;
      pointsData.cartesianZ[i] = floati;

      pointsData.colorRed[i] = 0;
      pointsData.colorGreen[i] = 0;
      pointsData.colorBlue[i] = 255;
   }

   try
   {
      int64_t index = writer->NewData3D( header );

      e57::CompressedVectorWriter cvWriter =
         writer->SetUpData3DPointsData( index, cNumPoints, pointsData );

      cvWriter.write( cNumPoints );
      cvWriter.close();
   }
   catch ( e57::E57Exception &err )
   {
      FAIL() << err.errorStr() << ": " << err.context();
   }

   delete writer;
}

// https://github.com/asmaloney/libE57Format/issues/160
TEST( SimpleWriter, MinMaxIssuesCartesianFloat )
{
   e57::WriterOptions options;
   options.guid = "Cartesian Points Min/Max Float File GUID";

   e57::Writer *writer = nullptr;

   E57_ASSERT_NO_THROW(
      writer = new e57::Writer( "./write-tests/CartesianPointsMinMaxFloat.e57", options ) );

   constexpr int64_t cNumPoints = 1025;

   e57::Data3D header;
   header.guid = "Cartesian Points Min/Max Float Header GUID";
   header.pointCount = cNumPoints;
   header.pointFields.cartesianFieldsEnabled = true;

   // Using any of these (as ScaledInteger) without setting their min/max explicitly should not fail
   header.pointFields.pointRangeNodeType = e57::NumericalNodeType::ScaledInteger;
   header.pointFields.pointRangeScale = 0.1;
   header.pointFields.timeStampField = true;
   header.pointFields.timeNodeType = e57::NumericalNodeType::ScaledInteger;
   header.pointFields.timeScale = 0.1;

   e57::Data3DPointsFloat pointsData( header );

   for ( int64_t i = 0; i < cNumPoints; ++i )
   {
      auto floati = static_cast<float>( i );
      pointsData.cartesianX[i] = floati + i;
      pointsData.cartesianY[i] = floati - 1;
      pointsData.cartesianZ[i] = floati;
      pointsData.timeStamp[i] = floati;
   }

   try
   {
      writer->WriteData3DData( header, pointsData );
   }
   catch ( e57::E57Exception &err )
   {
      FAIL() << err.errorStr() << ": " << err.context();
   }

   delete writer;

   EXPECT_EQ( header.cartesianBounds.xMinimum, 0.0 );
   EXPECT_EQ( header.cartesianBounds.xMaximum, 2048.0 );
   EXPECT_EQ( header.cartesianBounds.yMinimum, -1.0 );
   EXPECT_EQ( header.cartesianBounds.yMaximum, 1023.0 );
   EXPECT_EQ( header.cartesianBounds.zMinimum, 0.0 );
   EXPECT_EQ( header.cartesianBounds.zMaximum, 1024.0 );

   EXPECT_EQ( header.pointFields.timeMinimum, 0.0 );
   EXPECT_EQ( header.pointFields.timeMaximum, 1024.0 );
}

// https://github.com/asmaloney/libE57Format/issues/160
TEST( SimpleWriter, MinMaxIssuesSphericalDouble )
{
   e57::WriterOptions options;
   options.guid = "Spherical Points Min/Max Double File GUID";

   e57::Writer *writer = nullptr;

   E57_ASSERT_NO_THROW(
      writer = new e57::Writer( "./write-tests/SphericalPointsMinMaxDouble.e57", options ) );

   constexpr int64_t cNumPoints = 1025;

   e57::Data3D header;
   header.guid = "Spherical Points Min/Max Double Header GUID";
   header.pointCount = cNumPoints;
   header.pointFields.sphericalFieldsEnabled = true;

   // Using any of these (as ScaledInteger) without setting their min/max explicitly should not fail
   header.pointFields.pointRangeNodeType = e57::NumericalNodeType::ScaledInteger;
   header.pointFields.pointRangeScale = 0.1;
   header.pointFields.timeStampField = true;
   header.pointFields.timeNodeType = e57::NumericalNodeType::ScaledInteger;
   header.pointFields.timeScale = 0.1;

   e57::Data3DPointsDouble pointsData( header );

   for ( int64_t i = 0; i < cNumPoints; ++i )
   {
      auto floati = static_cast<float>( i );
      pointsData.sphericalRange[i] = floati;
      pointsData.sphericalAzimuth[i] = -0.5 + floati / cNumPoints;
      pointsData.sphericalElevation[i] = -0.5 + floati / cNumPoints;
      pointsData.timeStamp[i] = floati;
   }

   try
   {
      writer->WriteData3DData( header, pointsData );
   }
   catch ( e57::E57Exception &err )
   {
      FAIL() << err.errorStr() << ": " << err.context();
   }

   delete writer;

   EXPECT_EQ( header.sphericalBounds.rangeMinimum, 0.0 );
   EXPECT_EQ( header.sphericalBounds.rangeMaximum, 1024.0 );

   EXPECT_EQ( header.pointFields.timeMinimum, 0.0 );
   EXPECT_EQ( header.pointFields.timeMaximum, 1024.0 );
}

// Check that we don't overwrite the user's min/max data when we use the float version
TEST( SimpleWriter, MinMaxOverwriteUserDataFloat )
{
   e57::WriterOptions options;
   options.guid = "Min/Max Overwrite User Data Float File GUID";

   e57::Writer *writer = nullptr;

   E57_ASSERT_NO_THROW(
      writer = new e57::Writer( "./write-tests/MinMaxOverwriteUserDataFloat.e57", options ) );

   constexpr int64_t cNumPoints = 10;

   e57::Data3D header;
   header.guid = "Min/Max Overwrite User Data Float Header GUID";
   header.pointCount = cNumPoints;
   header.pointFields.cartesianFieldsEnabled = true;

   // Set a min/max on the time field
   header.pointFields.timeStampField = true;
   header.pointFields.timeNodeType = e57::NumericalNodeType::ScaledInteger;
   header.pointFields.timeScale = 0.1;
   header.pointFields.timeMinimum = -1.0;
   header.pointFields.timeMaximum = 2048.0;

   e57::Data3DPointsFloat pointsData( header );

   for ( int64_t i = 0; i < cNumPoints; ++i )
   {
      auto floati = static_cast<float>( i );
      pointsData.cartesianX[i] = floati;
      pointsData.cartesianY[i] = floati;
      pointsData.cartesianZ[i] = floati;
      pointsData.timeStamp[i] = floati + 0.1f;
   }

   try
   {
      writer->WriteData3DData( header, pointsData );
   }
   catch ( e57::E57Exception &err )
   {
      FAIL() << err.errorStr() << ": " << err.context();
   }

   delete writer;

   EXPECT_EQ( header.pointFields.timeMinimum, -1.0 );
   EXPECT_EQ( header.pointFields.timeMaximum, 2048.0 );
}

// Checks that an integer timestamp with a minimum > 0 does not cause an exception
TEST( SimpleWriter, MinMaxIssuesIntegerNode )
{
   e57::WriterOptions options;
   options.guid = "MinMax Issues Integer File GUID";

   e57::Writer *writer = nullptr;

   E57_ASSERT_NO_THROW(
      writer = new e57::Writer( "./write-tests/MinMaxIssuesIntegerNode.e57", options ) );

   constexpr int64_t cNumPoints = 8;

   e57::Data3D header;
   header.guid = "MinMax Issues Integer Header GUID";
   header.pointCount = cNumPoints;
   header.pointFields.cartesianFieldsEnabled = true;

   header.pointFields.intensityField = true;
   header.pointFields.intensityNodeType = e57::NumericalNodeType::Integer;

   header.pointFields.timeStampField = true;
   header.pointFields.timeNodeType = e57::NumericalNodeType::Integer;

   e57::Data3DPointsFloat pointsData( header );

   for ( int64_t i = 0; i < cNumPoints; ++i )
   {
      auto floati = static_cast<float>( i );
      pointsData.cartesianX[i] = floati;
      pointsData.cartesianY[i] = floati;
      pointsData.cartesianZ[i] = floati;
      pointsData.intensity[i] = ( i % 2 ) ? 1.0 : 0.0;
      pointsData.timeStamp[i] = floati + 1;
   }

   try
   {
      writer->WriteData3DData( header, pointsData );
   }
   catch ( e57::E57Exception &err )
   {
      FAIL() << err.errorStr() << ": " << err.context();
   }

   delete writer;

   EXPECT_EQ( header.pointFields.timeMinimum, 1.0 );
   EXPECT_EQ( header.pointFields.timeMaximum, 8.0 );
}

// Checks that a scaled integer timestamp with a minimum > 0 does not cause an exception
TEST( SimpleWriter, MinMaxIssuesScaledIntegerNode )
{
   e57::WriterOptions options;
   options.guid = "MinMax Issues Scaled Integer File GUID";

   e57::Writer *writer = nullptr;

   E57_ASSERT_NO_THROW(
      writer = new e57::Writer( "./write-tests/MinMaxIssuesScaledIntegerNode.e57", options ) );

   constexpr int64_t cNumPoints = 8;

   e57::Data3D header;
   header.guid = "MinMax Issues Scaled Integer Header GUID";
   header.pointCount = cNumPoints;
   header.pointFields.cartesianFieldsEnabled = true;

   header.pointFields.timeStampField = true;
   header.pointFields.timeNodeType = e57::NumericalNodeType::ScaledInteger;
   header.pointFields.timeScale = 0.1;

   e57::Data3DPointsFloat pointsData( header );

   for ( int64_t i = 0; i < cNumPoints; ++i )
   {
      auto floati = static_cast<float>( i );
      pointsData.cartesianX[i] = floati + 0.22;
      pointsData.cartesianY[i] = floati;
      pointsData.cartesianZ[i] = floati;
      pointsData.timeStamp[i] = floati + 1;
   }

   try
   {
      writer->WriteData3DData( header, pointsData );
   }
   catch ( e57::E57Exception &err )
   {
      FAIL() << err.errorStr() << ": " << err.context();
   }

   delete writer;

   EXPECT_EQ( header.pointFields.timeMinimum, 1.0 );
   EXPECT_EQ( header.pointFields.timeMaximum, 8.0 );
}

// Checks that a float timestamp with a minimum > 0.0 does not cause an exception
TEST( SimpleWriter, MinMaxIssuesFloatNode )
{
   e57::WriterOptions options;
   options.guid = "MinMax Issues Float File GUID";

   e57::Writer *writer = nullptr;

   E57_ASSERT_NO_THROW( writer =
                           new e57::Writer( "./write-tests/MinMaxIssuesFloatNode.e57", options ) );

   constexpr int64_t cNumPoints = 8;

   e57::Data3D header;
   header.guid = "MinMax Issues Float Header GUID";
   header.pointCount = cNumPoints;
   header.pointFields.cartesianFieldsEnabled = true;

   header.pointFields.timeStampField = true;

   e57::Data3DPointsFloat pointsData( header );

   for ( int64_t i = 0; i < cNumPoints; ++i )
   {
      auto floati = static_cast<float>( i );
      pointsData.cartesianX[i] = floati;
      pointsData.cartesianY[i] = floati;
      pointsData.cartesianZ[i] = floati;
      pointsData.timeStamp[i] = floati + 1;
   }

   try
   {
      writer->WriteData3DData( header, pointsData );
   }
   catch ( e57::E57Exception &err )
   {
      FAIL() << err.errorStr() << ": " << err.context();
   }

   delete writer;

   EXPECT_EQ( header.pointFields.timeMinimum, 1.0 );
   EXPECT_EQ( header.pointFields.timeMaximum, 8.0 );
}

// Checks that a constant timestamp when using ScaledInteger with a scale != 1.0 does not cause an
// exception
TEST( SimpleWriter, ConstantIntegerNodeException )
{
   e57::WriterOptions options;
   options.guid = "Constant Integer Node Exception File GUID";

   e57::Writer *writer = nullptr;

   E57_ASSERT_NO_THROW(
      writer = new e57::Writer( "./write-tests/ConstantIntegerNodeException.e57", options ) );

   constexpr int64_t cNumPoints = 8;

   e57::Data3D header;
   header.guid = "Constant Integer Node Exception Header GUID";
   header.pointCount = cNumPoints;
   header.pointFields.cartesianFieldsEnabled = true;

   header.pointFields.timeStampField = true;
   header.pointFields.timeNodeType = e57::NumericalNodeType::ScaledInteger;
   header.pointFields.timeScale = 0.1;

   e57::Data3DPointsFloat pointsData( header );

   for ( int64_t i = 0; i < cNumPoints; ++i )
   {
      auto floati = static_cast<float>( i );
      pointsData.cartesianX[i] = floati;
      pointsData.cartesianY[i] = floati;
      pointsData.cartesianZ[i] = floati;
      pointsData.timeStamp[i] = 42.0;
   }

   try
   {
      writer->WriteData3DData( header, pointsData );
   }
   catch ( e57::E57Exception &err )
   {
      FAIL() << err.errorStr() << ": " << err.context();
   }

   delete writer;

   EXPECT_EQ( header.pointFields.timeMinimum, 42 );
   EXPECT_EQ( header.pointFields.timeMaximum, 42 );
}
