/* Shader.cpp
Copyright (c) 2014 by Michael Zahniser

Endless Sky is free software: you can redistribute it and/or modify it under the
terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later version.

Endless Sky is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with
this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "Shader.h"

#include "../Logger.h"

#include <cctype>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

namespace {
	void ReplaceAll(string &text, const string &from, const string &to)
	{
		size_t position = 0;
		while((position = text.find(from, position)) != string::npos)
		{
			text.replace(position, from.size(), to);
			position += to.size();
		}
	}
}



void Shader::Load(const char *vertex, const char *fragment)
{
	string vStr(vertex);
	size_t firstLineEnd = vStr.find('\n');
	string header = (firstLineEnd != string::npos) ? vStr.substr(0, firstLineEnd) : "unknown";
	Logger::Log("Compiling shader: " + header, Logger::Level::INFO);


	GLuint vertexShader = Compile(vertex, GL_VERTEX_SHADER);
	GLuint fragmentShader = Compile(fragment, GL_FRAGMENT_SHADER);

	program = glCreateProgram();
	if(!program)
		throw runtime_error("Creating OpenGL shader program failed.");

	glAttachShader(program, vertexShader);
	glAttachShader(program, fragmentShader);

	glLinkProgram(program);
	// Clear any errors left over from previous operations.
	while(glGetError() != GL_NO_ERROR)
		;

	GLint linkStatus = -1;
	glGetProgramiv(program, GL_LINK_STATUS, &linkStatus);
	GLenum linkError = glGetError();

	GLint activeUniforms = -1;
	glGetProgramiv(program, GL_ACTIVE_UNIFORMS, &activeUniforms);
	GLenum uniformError = glGetError();

	GLint activeAttributes = -1;
	glGetProgramiv(program, GL_ACTIVE_ATTRIBUTES, &activeAttributes);
	GLenum attributeError = glGetError();

	GLint scaleLocation = glGetUniformLocation(program, "scale");
	GLenum scaleError = glGetError();

	GLint offsetLocation = glGetAttribLocation(program, "offset");
	GLenum offsetError = glGetError();

	Logger::Log(
		"Shader diagnostics:"
		" program=" + to_string(program) +
		" linked=" + to_string(linkStatus) +
		" linkError=" + to_string(linkError) +
		" uniforms=" + to_string(activeUniforms) +
		" uniformError=" + to_string(uniformError) +
		" attributes=" + to_string(activeAttributes) +
		" attributeError=" + to_string(attributeError) +
		" scale=" + to_string(scaleLocation) +
		" scaleError=" + to_string(scaleError) +
		" offset=" + to_string(offsetLocation) +
		" offsetError=" + to_string(offsetError),
		Logger::Level::INFO
	);

	#ifndef ES_VITA
	glDetachShader(program, vertexShader);
	glDetachShader(program, fragmentShader);
	#endif

	GLint status;
	glGetProgramiv(program, GL_LINK_STATUS, &status);
	if(status == GL_FALSE)
	{
		GLint maxLength = 0;
		glGetProgramiv(program, GL_INFO_LOG_LENGTH, &maxLength);
		vector<GLchar> infoLog(maxLength);
		glGetProgramInfoLog(program, maxLength, &maxLength, &infoLog[0]);
		string error(infoLog.data());
		Logger::Log(error, Logger::Level::ERROR);

		throw runtime_error("Linking OpenGL shader program failed.");
	}
}



GLuint Shader::Object() const noexcept
{
	return program;
}



GLint Shader::Attrib(const char *name) const
{
	GLint attrib = glGetAttribLocation(program, name);

	if(attrib == -1)
	{
		GLenum err = glGetError();
		GLint count = 0;
		glGetProgramiv(program, GL_ACTIVE_UNIFORMS, &count);

		string activeList;
		for(GLint i = 0; i < count; ++i)
		{
			char uName[128];
			GLsizei len = 0;
			GLint size = 0;
			GLenum type = 0;
			glGetActiveUniform(program, i, sizeof(uName), &len, &size, &type, uName);
			activeList += string(uName, len) + " ";
		}

		Logger::Log("Uniform \"" + string(name) + "\" not found. glError=" + to_string(err)
			+ " | Active uniforms (" + to_string(count) + "): [" + activeList + "]", Logger::Level::ERROR);
		throw runtime_error("Attribute \"" + string(name) + "\" not found in file" + to_string(program) + ".");
	}

	return attrib;
}



GLint Shader::Uniform(const char *name) const
{
	GLint uniform = glGetUniformLocation(program, name);

	if(uniform == -1)
	{
		GLenum err = glGetError();
		GLint count = 0;
		glGetProgramiv(program, GL_ACTIVE_UNIFORMS, &count);

		string activeList;
		for(GLint i = 0; i < count; ++i)
		{
			char uName[128];
			GLsizei len = 0;
			GLint size = 0;
			GLenum type = 0;
			glGetActiveUniform(program, i, sizeof(uName), &len, &size, &type, uName);
			activeList += string(uName, len) + " ";
		}

		Logger::Log("Uniform \"" + string(name) + "\" not found. glError=" + to_string(err)
			+ " | Active uniforms (" + to_string(count) + "): [" + activeList + "]", Logger::Level::ERROR);
		throw runtime_error("Uniform \"" + string(name) + "\" not found in file" + to_string(program) + ".");
	}

	return uniform;
}



GLuint Shader::Compile(const char *str, GLenum type)
{
	GLuint object = glCreateShader(type);
	if(!object)
		throw runtime_error("Shader creation failed.");

	string contents(str);
	if(contents.find("\n//autoversion off\n") == string::npos
		&& !contents.starts_with("//autoversion off\n")
		&& !contents.ends_with("\n//autoversion off"))
	{
		static string version;
		if(version.empty())
		{
#ifdef ES_VITA
			version = "#version 100\n";
#else
			version = "#version ";
			string glsl = reinterpret_cast<const char *>(glGetString(GL_SHADING_LANGUAGE_VERSION));
			bool found = false;
			for(char c : glsl)
			{
				if(!found && !isdigit(c))
					continue;
				if(isspace(c))
					break;
				if(isdigit(c))
				{
					found = true;
					version += c;
				}
			}
#ifdef ES_GLES
			version += " es\n";
#else
			version += '\n';
#endif
#endif
		}
		contents = version + contents;
	}

#ifdef ES_VITA
	size_t versionEnd = contents.find('\n');
	if(versionEnd != string::npos)
		contents.insert(versionEnd + 1, "#define ES_VITA\n");
	ReplaceAll(contents, "\nin ", type == GL_VERTEX_SHADER ? "\nattribute " : "\nvarying mediump ");
	if(type == GL_VERTEX_SHADER)
		ReplaceAll(contents, "\nout ", "\nvarying mediump ");
	else
		ReplaceAll(contents, "\nout vec4 finalColor;", "\n#define finalColor gl_FragColor");
	ReplaceAll(contents, "texture(", "texture2D(");
#endif

	const GLchar *cText = contents.c_str();

	Logger::Log(
		string(type == GL_VERTEX_SHADER ? "VERTEX" : "FRAGMENT") +
		" SHADER SOURCE:\n" + contents,
		Logger::Level::INFO
	);

	glShaderSource(object, 1, &cText, nullptr);
	glCompileShader(object);

	GLint status;
	glGetShaderiv(object, GL_COMPILE_STATUS, &status);
	if(status == GL_FALSE)
	{
		static constexpr int SIZE = 4096;
		GLchar message[SIZE];
		GLsizei length;

		glGetShaderInfoLog(object, SIZE, &length, message);
		Logger::Log(contents + string(message, length), Logger::Level::ERROR);
		throw runtime_error("Shader compilation failed.");
	}

	return object;
}
