---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 11:44:25 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 32 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 79 |
| Sample Rate | 1.32/sec |
| Health Score | 82% |
| Threads | 9 |
| Allocations | 79 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 7 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (2 unique values: 32-64 cores)</summary>

```
1797439072 32
1797439077 32
1797439082 32
1797439087 32
1797439092 32
1797439097 32
1797439102 64
1797439107 64
1797439112 32
1797439117 32
1797439122 32
1797439127 32
1797439132 32
1797439137 32
1797439142 32
1797439147 32
1797439152 32
1797439157 32
1797439162 32
1797439167 32
```
</details>

---

