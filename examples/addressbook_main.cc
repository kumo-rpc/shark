// Copyright (C) 2026 Kumo inc. and its affiliates. All Rights Reserved.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//

#include <examples/addressbook.sk.h>
#include <shark/persist/text/text_serializer.h>

#include <iostream>
#include <string>

int main() {
    example::addressbook::PhoneNumber mobile;
    mobile.number = "555-0100";
    mobile.mark_number();
    mobile.type = example::addressbook::PhoneType::MOBILE;
    mobile.mark_type();

    example::addressbook::Person person;
    person.name = "Ada";
    person.mark_name();
    person.id = 1;
    person.mark_id();
    person.email = "ada@example.com";
    person.mark_email();
    person.phones = {mobile};
    person.mark_phones();

    example::addressbook::AddressBook book;
    book.people = {person};
    book.mark_people();

    shark::TextSerializer serializer;
    const turbo::Status status = book.serialize(&serializer);
    if (!status.ok()) {
        std::cerr << status.message() << '\n';
        return 1;
    }
    std::cout << serializer.text() << '\n';
    return 0;
}
