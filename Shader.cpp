//
//  Shader.cpp
//  Lab3
//
//  Created by CGIS on 05/10/2016.
//  Copyright © 2016 CGIS. All rights reserved.
//

#include "Shader.hpp"
#include <iostream>
#include <sstream>
#include <glm/gtc/type_ptr.hpp>

#define SHADER_LOG_SIZE 512

namespace gps {
    std::string Shader::readShaderFile(std::string fileName) {

        std::ifstream shaderFile;
        std::string shaderString;
        
        //open shader file
        shaderFile.open(fileName);
        
        std::stringstream shaderStringStream;
        
        //read shader content into stream
        shaderStringStream << shaderFile.rdbuf();
        
        //close shader file
        shaderFile.close();
        
        //convert stream into GLchar array
        shaderString = shaderStringStream.str();
        return shaderString;
    }
    
    void Shader::shaderCompileLog(GLuint shaderId) {

        GLint success;
        GLchar infoLog[SHADER_LOG_SIZE];
        
        //check compilation info
        glGetShaderiv(shaderId, GL_COMPILE_STATUS, &success);

        if(!success) {

            glGetShaderInfoLog(shaderId, SHADER_LOG_SIZE, NULL, infoLog);
            std::cout << "Shader compilation error\n" << infoLog << std::endl;
        }
    }
    
    void Shader::shaderLinkLog(GLuint shaderProgramId) {

        GLint success;
        GLchar infoLog[SHADER_LOG_SIZE];
        
        //check linking info
        glGetProgramiv(shaderProgramId, GL_LINK_STATUS, &success);
        if(!success) {
            glGetProgramInfoLog(shaderProgram, SHADER_LOG_SIZE, NULL, infoLog);
            std::cout << "Shader linking error\n" << infoLog << std::endl;
        }
    }
    
    void Shader::loadShader(std::string vertexShaderFileName, std::string fragmentShaderFileName) {

        //read, parse and compile the vertex shader
        std::string v = readShaderFile(vertexShaderFileName);
        const GLchar* vertexShaderString = v.c_str();
        GLuint vertexShader;
        vertexShader = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vertexShader, 1, &vertexShaderString, NULL);
        glCompileShader(vertexShader);
        //check compilation status
        shaderCompileLog(vertexShader);
        
        //read, parse and compile the vertex shader
        std::string f = readShaderFile(fragmentShaderFileName);
        const GLchar* fragmentShaderString = f.c_str();
        GLuint fragmentShader;
        fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fragmentShader, 1, &fragmentShaderString, NULL);
        glCompileShader(fragmentShader);
        //check compilation status
        shaderCompileLog(fragmentShader);
        
        //attach and link the shader programs
        this->shaderProgram = glCreateProgram();
        glAttachShader(this->shaderProgram, vertexShader);
        glAttachShader(this->shaderProgram, fragmentShader);
        glLinkProgram(this->shaderProgram);
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        //check linking info
        shaderLinkLog(this->shaderProgram);
    }
    
    void Shader::useShaderProgram() {

        glUseProgram(this->shaderProgram);
    }

    void Shader::setInt(const char* name, int value) {
        GLint location = glGetUniformLocation(shaderProgram, name);
        glUniform1i(location, value);
    }

    void Shader::setBool(const char* name, bool value) {
        GLint location = glGetUniformLocation(shaderProgram, name);
        glUniform1i(location, value);
    }

    void Shader::setFloat(const char* name, float value) {
        GLint location = glGetUniformLocation(shaderProgram, name);
        glUniform1f(location, value);
    }

    void Shader::setVec3(const char* name, const glm::vec3& value) {
        GLint location = glGetUniformLocation(shaderProgram, name);
        glUniform3fv(location, 1, glm::value_ptr(value));
    }

    void Shader::setMat3(const char* name, const glm::mat3& value) {
        GLint location = glGetUniformLocation(shaderProgram, name);
        glUniformMatrix3fv(location, 1, GL_FALSE, glm::value_ptr(value));
    }

    void Shader::setMat4(const char* name, const glm::mat4& value) {
        GLint location = glGetUniformLocation(shaderProgram, name);
        glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(value));
    }

    void Shader::setFloatArray(const char* name, const float* value, int count) {
        GLint location = glGetUniformLocation(shaderProgram, name);
        glUniform1fv(location, count, value);
    }

    void Shader::setMat4Array(const char* name, const glm::mat4* value, int count) {
        GLint location = glGetUniformLocation(shaderProgram, name);
        glUniformMatrix4fv(location, count, GL_FALSE, glm::value_ptr(value[0]));
    }

    void Shader::cleanup() {
        glDeleteProgram(shaderProgram);
        shaderProgram = 0;
    }
}
