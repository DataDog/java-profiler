---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 11:44:26 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 82 |
| CPU Cores (end) | 85 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 134 |
| Sample Rate | 2.23/sec |
| Health Score | 139% |
| Threads | 9 |
| Allocations | 77 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 11 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (3 unique values: 80-85 cores)</summary>

```
1797439077 82
1797439082 80
1797439087 80
1797439092 80
1797439097 80
1797439102 82
1797439107 82
1797439112 82
1797439117 82
1797439122 82
1797439127 82
1797439132 82
1797439137 82
1797439142 85
1797439147 85
1797439152 85
1797439157 85
1797439162 85
1797439167 85
1797439172 85
```
</details>

---

