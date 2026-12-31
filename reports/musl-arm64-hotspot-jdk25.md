---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-31 00:04:05 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 87 |
| Sample Rate | 1.45/sec |
| Health Score | 91% |
| Threads | 11 |
| Allocations | 47 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 10 |
| Allocations | 29 |

<details>
<summary>CPU Timeline (2 unique values: 28-30 cores)</summary>

```
1798693172 30
1798693177 30
1798693182 30
1798693187 30
1798693192 30
1798693197 30
1798693202 30
1798693207 30
1798693212 30
1798693217 30
1798693222 30
1798693227 30
1798693232 30
1798693237 30
1798693242 30
1798693247 28
1798693252 28
1798693257 28
1798693262 28
1798693267 28
```
</details>

---

