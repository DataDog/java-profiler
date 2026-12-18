---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-18 09:32:07 EST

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
| CPU Cores (start) | 33 |
| CPU Cores (end) | 41 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 67 |
| Sample Rate | 1.12/sec |
| Health Score | 70% |
| Threads | 11 |
| Allocations | 83 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 6 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (5 unique values: 32-42 cores)</summary>

```
1797604112 33
1797604117 33
1797604122 34
1797604127 34
1797604132 34
1797604137 34
1797604142 32
1797604147 32
1797604152 32
1797604157 32
1797604162 42
1797604167 42
1797604172 42
1797604177 42
1797604182 42
1797604187 42
1797604192 42
1797604197 42
1797604202 42
1797604207 42
```
</details>

---

