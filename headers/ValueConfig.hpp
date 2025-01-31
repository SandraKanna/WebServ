/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ValueConfig.hpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sandra <sandra@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/28 21:11:15 by sandra            #+#    #+#             */
/*   Updated: 2025/01/30 20:21:08 by sandra           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <utility>

// Base class
class ConfigValue {
public:
	virtual ~ConfigValue() {}
	virtual void print() const = 0; 
};

// Derivated: handle strings
class StringVal : public ConfigValue {
	public:
		StringVal(const std::string &value);
		void print() const;
		const std::string& getValue() const;

	private:
		std::string _value;
};

// Derivated: handle int
class IntVal : public ConfigValue {
public:
	IntVal(int value);
	void print() const;
	int getValue() const;

private:
	int _value;
};

// Derivated: handle list of strings
class StringListVal : public ConfigValue {
public:
	StringListVal(const std::vector<std::string> &values);
	void print() const;
	const std::vector<std::string> &getValue() const;

private:
	std::vector<std::string> _values;
};

// Derivated: handle list of pairs <int, string>
class IntStringPairListVal : public ConfigValue {
public:
	IntStringPairListVal(const std::vector<std::pair<int, std::string> > &pairs);
	void print() const;
	const std::vector<std::pair<int, std::string> > &getValue() const;

private:
	std::vector<std::pair<int, std::string> > _pairs;
};
