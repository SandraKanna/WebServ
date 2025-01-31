/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ValueConfig.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/28 21:14:11 by sandra            #+#    #+#             */
/*   Updated: 2025/01/31 13:02:30 by skanna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */


#include "ValueConfig.hpp"

// ---------------- strings --------------------- //
StringVal::StringVal(const std::string &value) : _value(value) {}

void StringVal::print() const {
	std::cout << _value << std::endl;
}

const std::string& StringVal::getValue() const {
	return (_value);
}

// ---------------- ints --------------------- //
IntVal::IntVal(int value) : _value(value) {}

void IntVal::print() const {
	std::cout << _value << std::endl;
}

int IntVal::getValue() const {
	return (_value);
}

// ---------------- string lists --------------------- //

StringListVal::StringListVal(const std::vector<std::string> &values) : _values(values) {}

void StringListVal::print() const {
	for (size_t i = 0; i < _values.size(); i++) {
		std::cout << _values[i] << " ";
	}
	std::cout << std::endl;
}

const std::vector<std::string>& StringListVal::getValue() const {
	return (_values);
}

// ---------------- int lists --------------------- //

IntListVal::IntListVal(const std::vector<u_int16_t> &values) : _values(values) {}

void IntListVal::print() const  {
	for (size_t i = 0; i < _values.size(); i++) {
		std::cout << _values[i] << " ";
	}
	std::cout << std::endl;
}

const std::vector<u_int16_t>& IntListVal::getValue() const {
	return (_values);
}
	
// IntStringPairListVal::IntStringPairListVal(const std::vector<std::pair<int, std::string> > &pairs) : _pairs(pairs) {}

// void IntStringPairListVal::print() const {
// 	for (size_t i = 0; i < _pairs.size(); i++) {
//         std::cout << _pairs[i].first << " -> " << _pairs[i].second << std::endl;
//     }
// }

// const std::vector<std::pair<int, std::string> >& IntStringPairListVal::getValue() const {
//     return (_pairs);
// }