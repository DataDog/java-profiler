---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-21 13:40:07 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 35 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 84 |
| Sample Rate | 1.40/sec |
| Health Score | 87% |
| Threads | 9 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 11 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (2 unique values: 30-35 cores)</summary>

```
1797878153 30
1797878158 30
1797878163 30
1797878169 30
1797878174 30
1797878179 30
1797878184 30
1797878189 30
1797878194 30
1797878199 30
1797878204 30
1797878209 30
1797878214 30
1797878219 30
1797878224 30
1797878229 30
1797878234 30
1797878239 30
1797878244 30
1797878249 30
```
</details>

---

