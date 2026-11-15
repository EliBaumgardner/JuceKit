"""Exception classes raised across the JuceLoader package."""


class LoaderError(Exception):
    """Failure reported to the user as a message."""


class UsageError(LoaderError):
    """Failure caused by invalid command-line usage."""
