#!/usr/bin/env python3
"""
Unit tests for the Hello World Application.

Tests cover:
- Basic greeting generation
- Multi-language support
- Fancy greeting mode
- Argument parsing
- Error handling
"""

import unittest
from unittest.mock import patch
from io import StringIO

import hello_world


class TestGreetings(unittest.TestCase):
    """Tests for the greeting generation functions."""

    def test_get_greeting_english(self):
        """Test English greeting retrieval."""
        result = hello_world.get_greeting("english")
        self.assertEqual(result, "Hello")

    def test_get_greeting_french(self):
        """Test French greeting retrieval."""
        result = hello_world.get_greeting("french")
        self.assertEqual(result, "Bonjour")

    def test_get_greeting_spanish(self):
        """Test Spanish greeting retrieval."""
        result = hello_world.get_greeting("spanish")
        self.assertEqual(result, "Hola")

    def test_get_greeting_case_insensitive(self):
        """Test that language lookup is case-insensitive."""
        result = hello_world.get_greeting("ENGLISH")
        self.assertEqual(result, "Hello")

    def test_get_greeting_invalid_language(self):
        """Test that invalid language raises ValueError."""
        with self.assertRaises(ValueError) as context:
            hello_world.get_greeting("klingon")
        self.assertIn("Unsupported language", str(context.exception))


class TestCreateGreeting(unittest.TestCase):
    """Tests for the create_greeting function."""

    def test_simple_greeting_default(self):
        """Test default simple greeting."""
        result = hello_world.create_greeting()
        self.assertEqual(result, "Hello, World!")

    def test_simple_greeting_with_name(self):
        """Test simple greeting with custom name."""
        result = hello_world.create_greeting(name="Alice")
        self.assertEqual(result, "Hello, Alice!")

    def test_greeting_different_language(self):
        """Test greeting in different language."""
        result = hello_world.create_greeting(name="Mundo", language="spanish")
        self.assertEqual(result, "Hola, Mundo!")

    def test_fancy_greeting_contains_name(self):
        """Test fancy greeting includes the name."""
        result = hello_world.create_greeting(name="Wizard", mode="fancy")
        self.assertIn("Wizard", result)
        self.assertIn("Hello", result)


class TestTimeOfDay(unittest.TestCase):
    """Tests for time-of-day determination."""

    @patch('hello_world.datetime')
    def test_dawn_hours(self, mock_datetime):
        """Test dawn detection (5am-12pm)."""
        mock_datetime.now.return_value.hour = 8
        result = hello_world.get_time_of_day()
        self.assertEqual(result, "dawn")

    @patch('hello_world.datetime')
    def test_midday_hours(self, mock_datetime):
        """Test midday detection (12pm-5pm)."""
        mock_datetime.now.return_value.hour = 14
        result = hello_world.get_time_of_day()
        self.assertEqual(result, "midday")

    @patch('hello_world.datetime')
    def test_evening_hours(self, mock_datetime):
        """Test evening detection (5pm-9pm)."""
        mock_datetime.now.return_value.hour = 19
        result = hello_world.get_time_of_day()
        self.assertEqual(result, "evening")

    @patch('hello_world.datetime')
    def test_night_hours(self, mock_datetime):
        """Test night detection (9pm-5am)."""
        mock_datetime.now.return_value.hour = 23
        result = hello_world.get_time_of_day()
        self.assertEqual(result, "night")


class TestArgumentParsing(unittest.TestCase):
    """Tests for command-line argument parsing."""

    def test_default_arguments(self):
        """Test default argument values."""
        args = hello_world.parse_arguments([])
        self.assertIsNone(args.name)
        self.assertEqual(args.language, "english")
        self.assertEqual(args.mode, "simple")
        self.assertFalse(args.verbose)

    def test_name_argument(self):
        """Test --name argument parsing."""
        args = hello_world.parse_arguments(["--name", "Alice"])
        self.assertEqual(args.name, "Alice")

    def test_language_argument(self):
        """Test --language argument parsing."""
        args = hello_world.parse_arguments(["--language", "french"])
        self.assertEqual(args.language, "french")

    def test_mode_argument(self):
        """Test --mode argument parsing."""
        args = hello_world.parse_arguments(["--mode", "fancy"])
        self.assertEqual(args.mode, "fancy")

    def test_verbose_argument(self):
        """Test --verbose flag."""
        args = hello_world.parse_arguments(["--verbose"])
        self.assertTrue(args.verbose)

    def test_short_arguments(self):
        """Test short argument forms."""
        args = hello_world.parse_arguments(["-n", "Bob", "-l", "german", "-m", "fancy", "-v"])
        self.assertEqual(args.name, "Bob")
        self.assertEqual(args.language, "german")
        self.assertEqual(args.mode, "fancy")
        self.assertTrue(args.verbose)


class TestMainFunction(unittest.TestCase):
    """Tests for the main entry point."""

    @patch('sys.stdout', new_callable=StringIO)
    def test_main_basic_output(self, mock_stdout):
        """Test basic main function output."""
        exit_code = hello_world.main([])
        self.assertEqual(exit_code, 0)
        self.assertIn("Hello, World!", mock_stdout.getvalue())

    @patch('sys.stdout', new_callable=StringIO)
    def test_main_with_name(self, mock_stdout):
        """Test main function with name argument."""
        exit_code = hello_world.main(["--name", "Test"])
        self.assertEqual(exit_code, 0)
        self.assertIn("Hello, Test!", mock_stdout.getvalue())

    @patch('sys.stdout', new_callable=StringIO)
    def test_main_list_languages(self, mock_stdout):
        """Test listing supported languages."""
        exit_code = hello_world.main(["--list-languages"])
        self.assertEqual(exit_code, 0)
        output = mock_stdout.getvalue()
        self.assertIn("Supported Languages", output)
        self.assertIn("English", output)


class TestDisplayLanguages(unittest.TestCase):
    """Tests for the language display function."""

    @patch('sys.stdout', new_callable=StringIO)
    def test_display_languages_output(self, mock_stdout):
        """Test that all languages are displayed."""
        hello_world.display_supported_languages()
        output = mock_stdout.getvalue()

        # Verify all supported languages are listed
        for lang in hello_world.GREETINGS.keys():
            self.assertIn(lang.capitalize(), output)


if __name__ == "__main__":
    unittest.main()
