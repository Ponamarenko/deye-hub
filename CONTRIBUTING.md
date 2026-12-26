# Contributing to Deye Hub

Thank you for your interest in contributing to Deye Hub! This document provides guidelines for contributing to the project.

## Development Setup

### Prerequisites
- Git
- Python 3.12+ (for server)
- Node.js 18+ (for mobile)
- PlatformIO (for firmware)
- Docker (for deployment)

### Clone the Repository
```bash
git clone https://github.com/Ponamarenko/deye-hub.git
cd deye-hub
```

### Project Structure
```
deye-hub/
├── firmware/          # ESP32-S3 firmware (PlatformIO)
├── server/           # FastAPI backend
├── mobile/           # Flutter mobile app
├── docs/             # Documentation
└── README.md
```

## Development Workflow

### 1. Fork and Clone
- Fork the repository on GitHub
- Clone your fork locally

### 2. Create a Feature Branch
```bash
git checkout -b feature/your-feature-name
```

### 3. Make Changes
- Follow the project's coding standards
- Write tests for new functionality
- Update documentation as needed

### 4. Test Your Changes
#### Firmware
```bash
cd firmware
pio run
pio test
```

#### Server
```bash
cd server
python -m pytest
```

#### Mobile
```bash
cd mobile
flutter test
flutter analyze
```

### 5. Commit and Push
```bash
git add .
git commit -m "feat: add your feature description"
git push origin feature/your-feature-name
```

### 6. Create Pull Request
- Go to your fork on GitHub
- Create a new pull request
- Fill out the PR template
- Link to relevant issues

## Coding Standards

### General
- Use meaningful variable and function names
- Follow the existing code style
- Write comments for complex logic
- Handle errors appropriately

### Python (Server)
- Follow PEP 8
- Use type hints
- Use async/await for I/O operations
- Use dependency injection

### Dart (Mobile)
- Follow Dart style guide
- Use const when possible
- Use null safety
- Implement proper error handling

### C++ (Firmware)
- Follow Arduino coding conventions
- Use PlatformIO build flags
- Implement proper error handling
- Use FreeRTOS tasks

## Testing

### Unit Tests
- Write tests for all public functions
- Use mocking for external dependencies
- Aim for 80%+ coverage

### Integration Tests
- Test API endpoints
- Test MQTT communication
- Test device protocols

### Manual Testing
- Test on real hardware when possible
- Test different device configurations
- Test error scenarios

## Documentation

### Code Documentation
- Use JSDoc for JavaScript/TypeScript
- Use docstrings for Python
- Use Dart comments for mobile

### API Documentation
- Update OpenAPI specs
- Include examples
- Document authentication

### User Documentation
- Update README files
- Add setup guides
- Include troubleshooting steps

## Issue Reporting

### Bug Reports
- Use the issue template
- Include steps to reproduce
- Provide expected vs actual behavior
- Include system information

### Feature Requests
- Use the feature request template
- Describe the use case
- Provide mockups if applicable
- List alternatives considered

## Code Review

### Review Process
- All PRs require review
- Address review comments
- Keep PRs focused and small
- Update tests based on feedback

### Review Checklist
- Code follows standards
- Tests pass
- Documentation is updated
- No breaking changes (unless intended)
- Security considerations addressed

## Deployment

### Development
- Use feature branches
- Test in staging environment
- Get approval before production

### Production
- Version releases properly
- Update documentation
- Monitor for issues
- Have rollback plan

## Community Guidelines

### Communication
- Be respectful and constructive
- Ask questions in issues/discussions
- Help other contributors
- Share knowledge

### Support
- Help users in discussions
- Answer issues when possible
- Create tutorials and guides
- Participate in community discussions

## License

By contributing to Deye Hub, you agree that your contributions will be licensed under the MIT License.

## Questions?

If you have questions about contributing, please:
- Open an issue
- Join discussions
- Contact maintainers directly

Thank you for helping improve Deye Hub!