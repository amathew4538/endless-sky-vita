/* test_imageBuffer.cpp
Copyright (c) 2026 by Amathew4538

Endless Sky is free software: you can redistribute it and/or modify it under the
terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later version.

Endless Sky is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with
this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "es-test.hpp"

#include "../../../source/image/ImageBuffer.h"
#include "../../../source/image/ImageFileData.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>

namespace {
	SCENARIO("Reading image dimensions without allocating pixel data", "[ImageBuffer]")
	{
		GIVEN("A multi-frame JPEG sprite")
		{
			const ImageFileData image("../../images/vita/star/smoke ring+0.jpg");
			ImageBuffer buffer(3);

			WHEN("only the dimensions are requested")
			{
				REQUIRE(buffer.Read(image, 0, true) == 1);
				THEN("the full animation buffer is not allocated")
				{
					CHECK(buffer.Width() == 2400);
					CHECK(buffer.Height() == 2400);
					CHECK(buffer.Frames() == 3);
					CHECK(buffer.Pixels() == nullptr);
				}
			}
		}

		GIVEN("A PNG sprite")
		{
			const ImageFileData image("../../images/vita/map/black hole 6+.png");
			ImageBuffer buffer;

			WHEN("only the dimensions are requested")
			{
				REQUIRE(buffer.Read(image, 0, true) == 1);
				THEN("the dimensions are recorded without pixel data")
				{
					CHECK(buffer.Width() == 135);
					CHECK(buffer.Height() == 135);
					CHECK(buffer.Pixels() == nullptr);
				}
			}
		}
	}



	SCENARIO("Rejecting malformed JPEG image data", "[ImageBuffer]")
	{
		const auto id = std::chrono::steady_clock::now().time_since_epoch().count();
		const std::filesystem::path path = std::filesystem::temp_directory_path()
			/ ("endless-sky-invalid-image-" + std::to_string(id) + ".jpg");
		{
			std::ofstream output(path, std::ios::binary);
			output << "not a JPEG";
			REQUIRE(output.good());
		}

		const ImageFileData image(path);
		ImageBuffer buffer;
		const bool loaded = buffer.Read(image);
		std::filesystem::remove(path);
		CHECK_FALSE(loaded);
	}
}
