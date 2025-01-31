/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ValueConfig.hpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/28 21:11:15 by sandra            #+#    #+#             */
/*   Updated: 2025/01/31 13:09:59 by skanna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <utility>
# include <cstdlib>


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

// Derivated: handle list of ints
class IntListVal : public ConfigValue {
	public:
		IntListVal(const std::vector<u_int16_t> &values);
		void print() const;
		const std::vector<u_int16_t>& getValue() const;

	private:
		std::vector<u_int16_t> _values;
};


// Derivated: handle list of pairs <int, string>
// class IntStringPairListVal : public ConfigValue {
// public:
// 	IntStringPairListVal(const std::vector<std::pair<int, std::string> > &pairs);
// 	void print() const;
// 	const std::vector<std::pair<int, std::string> > &getValue() const;

// private:
// 	std::vector<std::pair<int, std::string> > _pairs;
// };
