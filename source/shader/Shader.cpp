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

		string error;

		if(maxLength > 0)
		{
			vector<GLchar> infoLog(static_cast<size_t>(maxLength), '\0');
			GLsizei written = 0;

			glGetProgramInfoLog(
				program,
				maxLength,
				&written,
				infoLog.data()
			);

			if(written > 0)
				error.assign(infoLog.data(), static_cast<size_t>(written));
		}

		if(error.empty())
			error = "No program information log available.";

		Logger::Log(error, Logger::Level::ERROR);

		throw runtime_error("Linking OpenGL shader program failed.");
	}

#ifdef ES_VITA
	GLint activeUniforms = 0;
	GLint activeAttributes = 0;
	glGetProgramiv(program, GL_ACTIVE_UNIFORMS, &activeUniforms);
	glGetProgramiv(program, GL_ACTIVE_ATTRIBUTES, &activeAttributes);
	if(!activeUniforms && !activeAttributes)
		throw runtime_error("VitaGL linked a shader with no active uniforms or attributes. "
			"Check that libshacccg.suprx is available; Vita3K requires its PS Vita system firmware "
			"to be installed.");
#endif
}



GLuint Shader::Object() const noexcept
{
	return program;
}



GLint Shader::Attrib(const char *name) const
{
	GLint attrib = glGetAttribLocation(program, name);
	if(attrib == -1)
		throw runtime_error("Attribute \"" + string(name) + "\" not found.");

	return attrib;
}



GLint Shader::Uniform(const char *name) const
{
	GLint uniform = glGetUniformLocation(program, name);
	if(uniform == -1)
		throw runtime_error("Uniform \"" + string(name) + "\" not found.");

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
