use std::fmt;

use serde::{Deserialize, Serialize};

#[derive(Debug, Clone, Copy, PartialEq, Eq, Serialize, Deserialize)]
#[serde(rename_all = "snake_case")]
pub enum ErrorKind {
    InvalidInput,
    InvalidTimezone,
    SkippedDate,
    InvalidSavedData,
    NotFound,
    Internal,
    Unavailable,
}

impl ErrorKind {
    pub fn as_str(self) -> &'static str {
        match self {
            ErrorKind::InvalidInput => "invalid_input",
            ErrorKind::InvalidTimezone => "invalid_timezone",
            ErrorKind::SkippedDate => "skipped_date",
            ErrorKind::InvalidSavedData => "invalid_saved_data",
            ErrorKind::NotFound => "not_found",
            ErrorKind::Internal => "internal",
            ErrorKind::Unavailable => "unavailable",
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Serialize, Deserialize)]
#[serde(rename_all = "snake_case")]
pub enum ErrorDetail {
    Generic,
    EmptyName,
    DuplicateName,
    InvalidCoordinates,
    InvalidDate,
    SkippedDate,
    CorruptSavedData,
}

impl ErrorDetail {
    pub fn as_str(self) -> &'static str {
        match self {
            ErrorDetail::Generic => "generic",
            ErrorDetail::EmptyName => "empty_name",
            ErrorDetail::DuplicateName => "duplicate_name",
            ErrorDetail::InvalidCoordinates => "invalid_coordinates",
            ErrorDetail::InvalidDate => "invalid_date",
            ErrorDetail::SkippedDate => "skipped_date",
            ErrorDetail::CorruptSavedData => "corrupt_saved_data",
        }
    }
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct CoreError {
    pub kind: ErrorKind,
    pub detail: ErrorDetail,
    pub message: String,
}

impl CoreError {
    pub fn new(kind: ErrorKind, message: impl Into<String>) -> Self {
        Self::with_detail(kind, ErrorDetail::Generic, message)
    }

    pub fn with_detail(kind: ErrorKind, detail: ErrorDetail, message: impl Into<String>) -> Self {
        Self {
            kind,
            detail,
            message: message.into(),
        }
    }

    pub fn invalid_input(message: impl Into<String>) -> Self {
        Self::new(ErrorKind::InvalidInput, message)
    }

    pub fn invalid_input_detail(detail: ErrorDetail, message: impl Into<String>) -> Self {
        Self::with_detail(ErrorKind::InvalidInput, detail, message)
    }

    pub fn invalid_timezone(message: impl Into<String>) -> Self {
        Self::new(ErrorKind::InvalidTimezone, message)
    }

    pub fn skipped_date(message: impl Into<String>) -> Self {
        Self::with_detail(ErrorKind::SkippedDate, ErrorDetail::SkippedDate, message)
    }

    pub fn invalid_saved_data(message: impl Into<String>) -> Self {
        Self::new(ErrorKind::InvalidSavedData, message)
    }

    pub fn invalid_saved_data_detail(detail: ErrorDetail, message: impl Into<String>) -> Self {
        Self::with_detail(ErrorKind::InvalidSavedData, detail, message)
    }

    pub fn not_found(message: impl Into<String>) -> Self {
        Self::new(ErrorKind::NotFound, message)
    }

    pub fn internal(message: impl Into<String>) -> Self {
        Self::new(ErrorKind::Internal, message)
    }

    pub fn unavailable(message: impl Into<String>) -> Self {
        Self::new(ErrorKind::Unavailable, message)
    }
}

impl fmt::Display for CoreError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        write!(f, "{}: {}", self.kind.as_str(), self.message)
    }
}

impl std::error::Error for CoreError {}

pub type CoreResult<T> = Result<T, CoreError>;
