#!/usr/bin/env python3
"""
Hello World Application - A Production-Quality Greeting System

This module provides a robust, configurable greeting system with support for:
- Multiple languages and greeting styles
- Command-line argument parsing
- Logging configuration
- Extensible greeting modes

Usage:
    python hello_world.py                    # Basic greeting
    python hello_world.py --name "Wizard"    # Personalized greeting
    python hello_world.py --language french  # Greeting in French
    python hello_world.py --mode fancy       # Elaborate greeting style
    python hello_world.py --verbose          # Enable debug logging

Author: agent1 (Prompter Hawk Autonomous Agent)
"""

import argparse
import logging
import sys
from datetime import datetime
from typing import Optional

# Configure module logger
logger = logging.getLogger(__name__)

# Greeting translations for supported languages
GREETINGS = {
    "english": "Hello",
    "french": "Bonjour",
    "spanish": "Hola",
    "german": "Guten Tag",
    "italian": "Ciao",
    "japanese": "Konnichiwa",
    "portuguese": "Ola",
}

# Fancy greeting templates for elaborate mode
FANCY_TEMPLATES = {
    "dawn": "As the sun rises, {greeting}, {name}! May your day be filled with wonder.",
    "midday": "Under the bright sun, {greeting}, {name}! May productivity flow freely.",
    "evening": "As twilight approaches, {greeting}, {name}! May peace be upon you.",
    "night": "Under the stars, {greeting}, {name}! May dreams guide your path.",
}


def setup_logging(verbose: bool = False) -> None:
    """
    Configure logging for the application.

    Args:
        verbose: If True, set logging level to DEBUG; otherwise INFO.
    """
    log_level = logging.DEBUG if verbose else logging.INFO
    log_format = "%(asctime)s - %(name)s - %(levelname)s - %(message)s"
    logging.basicConfig(level=log_level, format=log_format)
    logger.debug("Logging configured at level: %s", logging.getLevelName(log_level))


def get_time_of_day() -> str:
    """
    Determine the current time of day for context-aware greetings.

    Returns:
        One of: 'dawn', 'midday', 'evening', 'night'
    """
    hour = datetime.now().hour
    if 5 <= hour < 12:
        return "dawn"
    elif 12 <= hour < 17:
        return "midday"
    elif 17 <= hour < 21:
        return "evening"
    else:
        return "night"


def get_greeting(language: str = "english") -> str:
    """
    Retrieve the greeting word for the specified language.

    Args:
        language: The language code (e.g., 'english', 'french')

    Returns:
        The greeting word in the specified language.

    Raises:
        ValueError: If the language is not supported.
    """
    language_lower = language.lower()
    if language_lower not in GREETINGS:
        supported = ", ".join(sorted(GREETINGS.keys()))
        raise ValueError(f"Unsupported language: '{language}'. Supported: {supported}")

    logger.debug("Retrieved greeting for language: %s", language)
    return GREETINGS[language_lower]


def create_greeting(
    name: Optional[str] = None,
    language: str = "english",
    mode: str = "simple"
) -> str:
    """
    Generate a greeting message based on the specified parameters.

    Args:
        name: The name to greet. Defaults to 'World' if not provided.
        language: The language for the greeting word.
        mode: Either 'simple' for a basic greeting or 'fancy' for elaborate output.

    Returns:
        The complete greeting message.
    """
    target_name = name if name else "World"
    base_greeting = get_greeting(language)

    logger.debug("Creating greeting for '%s' in %s mode", target_name, mode)

    if mode == "fancy":
        time_of_day = get_time_of_day()
        template = FANCY_TEMPLATES[time_of_day]
        message = template.format(greeting=base_greeting, name=target_name)
        logger.info("Generated fancy greeting for time period: %s", time_of_day)
    else:
        message = f"{base_greeting}, {target_name}!"
        logger.info("Generated simple greeting")

    return message


def display_supported_languages() -> None:
    """Print a formatted list of all supported languages."""
    print("\nSupported Languages:")
    print("-" * 30)
    for lang, greeting in sorted(GREETINGS.items()):
        print(f"  {lang.capitalize():12} - {greeting}")
    print()


def parse_arguments(args: Optional[list] = None) -> argparse.Namespace:
    """
    Parse command-line arguments.

    Args:
        args: List of arguments to parse. Defaults to sys.argv if None.

    Returns:
        Namespace containing the parsed arguments.
    """
    parser = argparse.ArgumentParser(
        description="A production-quality hello world greeting application.",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  %(prog)s                          Basic "Hello, World!" greeting
  %(prog)s --name Alice             Personalized greeting
  %(prog)s --language spanish       Greeting in Spanish
  %(prog)s --mode fancy             Time-aware elaborate greeting
  %(prog)s --list-languages         Show all supported languages
        """
    )

    parser.add_argument(
        "--name", "-n",
        type=str,
        default=None,
        help="Name to include in the greeting (default: World)"
    )

    parser.add_argument(
        "--language", "-l",
        type=str,
        default="english",
        choices=list(GREETINGS.keys()),
        help="Language for the greeting (default: english)"
    )

    parser.add_argument(
        "--mode", "-m",
        type=str,
        default="simple",
        choices=["simple", "fancy"],
        help="Greeting style: simple or fancy (default: simple)"
    )

    parser.add_argument(
        "--list-languages",
        action="store_true",
        help="Display all supported languages and exit"
    )

    parser.add_argument(
        "--verbose", "-v",
        action="store_true",
        help="Enable verbose debug logging"
    )

    parser.add_argument(
        "--version",
        action="version",
        version="%(prog)s 1.0.0"
    )

    return parser.parse_args(args)


def main(args: Optional[list] = None) -> int:
    """
    Main entry point for the hello world application.

    Args:
        args: Command-line arguments (for testing). Uses sys.argv if None.

    Returns:
        Exit code: 0 for success, 1 for errors.
    """
    try:
        parsed_args = parse_arguments(args)
        setup_logging(parsed_args.verbose)

        logger.debug("Application started with args: %s", parsed_args)

        if parsed_args.list_languages:
            display_supported_languages()
            return 0

        greeting = create_greeting(
            name=parsed_args.name,
            language=parsed_args.language,
            mode=parsed_args.mode
        )

        print(greeting)
        logger.debug("Greeting displayed successfully")
        return 0

    except ValueError as e:
        logger.error("Configuration error: %s", e)
        print(f"Error: {e}", file=sys.stderr)
        return 1
    except Exception as e:
        logger.exception("Unexpected error occurred")
        print(f"Unexpected error: {e}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
