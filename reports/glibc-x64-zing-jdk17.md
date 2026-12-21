---
layout: default
title: glibc-x64-zing-jdk17
---

## glibc-x64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-21 05:36:03 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 69 |
| CPU Cores (end) | 65 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 85 |
| Sample Rate | 1.42/sec |
| Health Score | 89% |
| Threads | 9 |
| Allocations | 49 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 10 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (3 unique values: 65-69 cores)</summary>

```
1797849107 69
1797849112 69
1797849117 69
1797849122 69
1797849127 69
1797849132 69
1797849137 69
1797849142 69
1797849147 69
1797849152 69
1797849157 67
1797849162 67
1797849167 67
1797849172 67
1797849177 67
1797849182 67
1797849187 67
1797849192 69
1797849197 69
1797849202 67
```
</details>

---

