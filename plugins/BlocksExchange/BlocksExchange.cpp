#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp> 
#include "BlocksExchange.h"


	const char* BlocksExchangeLoader::GetFormatName() const {
		return "BlocksExchange XML";
	}

	const char* BlocksExchangeLoader::GetFileTypeWildcard() const {
		return "BlocksExchange XML (*.xml)|*.xml|";
	}

	std::vector<Camera> BlocksExchangeLoader::Load(const std::string& path, const glm::dvec3& center) {
		std::vector<Camera> cameras;

		tinyxml2::XMLDocument doc;
		if (doc.LoadFile(path.c_str()) != tinyxml2::XML_SUCCESS) {
			//Log::Error("Cannot load XML file: " + path);
			return cameras;
		}

		tinyxml2::XMLElement* root = doc.FirstChildElement("BlocksExchange");
		if (!root) return cameras;

		tinyxml2::XMLElement* block = root->FirstChildElement("Block");
		if (!block) return cameras;

		tinyxml2::XMLElement* photogroups = block->FirstChildElement("Photogroups");
		if (!photogroups) return cameras;

		for (tinyxml2::XMLElement* pg = photogroups->FirstChildElement("Photogroup"); pg; pg = pg->NextSiblingElement("Photogroup")) {
			// internal parameters
			float sensorSize = pg->FirstChildElement("SensorSize")->FloatText();
			float focalLength = pg->FirstChildElement("FocalLength")->FloatText();

			int width = pg->FirstChildElement("ImageDimensions")->FirstChildElement("Width")->IntText();
			int height = pg->FirstChildElement("ImageDimensions")->FirstChildElement("Height")->IntText();

			//double cx = pg->FirstChildElement("PrincipalPoint")->FirstChildElement("x")->DoubleText();
			//double cy = pg->FirstChildElement("PrincipalPoint")->FirstChildElement("y")->DoubleText();

			float aspect = float(width) / float(height);
			float fov = glm::degrees(2.0f * atan((sensorSize * 0.5f) / focalLength));

			glm::mat4 projection = glm::perspective(glm::radians(fov), aspect, 0.1f, 100.0f);

			// photos
			for (tinyxml2::XMLElement* photo = pg->FirstChildElement("Photo"); photo; photo = photo->NextSiblingElement("Photo")) {
				tinyxml2::XMLElement* pose = photo->FirstChildElement("Pose");
				if (!pose) continue;

				// position
				tinyxml2::XMLElement* centerElement = pose->FirstChildElement("Center");
				double px = centerElement->FirstChildElement("x")->DoubleText();
				double py = centerElement->FirstChildElement("y")->DoubleText();
				double pz = centerElement->FirstChildElement("z")->DoubleText();


				glm::vec3 position = glm::dvec3(px, py, pz) - center;
				glm::vec3 rotated(
					position.x,
					position.z,
					-position.y
				);

				// rotation 3x3
				tinyxml2::XMLElement* rot = pose->FirstChildElement("Rotation");

				float M00 = rot->FirstChildElement("M_00")->FloatText();
				float M01 = rot->FirstChildElement("M_01")->FloatText();
				float M02 = rot->FirstChildElement("M_02")->FloatText();
				float M10 = rot->FirstChildElement("M_10")->FloatText();
				float M11 = rot->FirstChildElement("M_11")->FloatText();
				float M12 = rot->FirstChildElement("M_12")->FloatText();
				float M20 = rot->FirstChildElement("M_20")->FloatText();
				float M21 = rot->FirstChildElement("M_21")->FloatText();
				float M22 = rot->FirstChildElement("M_22")->FloatText();

				glm::mat3 R(
					glm::vec3(M00, M01, M02),
					glm::vec3(M10, M11, M12),
					glm::vec3(M20, M21, M22)
				);

				glm::mat3 fix(
					1, 0, 0,
					0, 0 , -1,
					0, 1, 0
				);

				R = fix * R;
			
				const glm::vec3& right = R[0];
				const glm::vec3& up = R[1];
				const glm::vec3& front = R[2];

				glm::mat4 view = glm::lookAt(rotated, rotated + front, up);
				cameras.emplace_back(view, rotated, projection, sensorSize, focalLength, width);
			}
		}

		return cameras;
	}