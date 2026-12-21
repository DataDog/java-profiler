---
layout: default
title: glibc-x64-zing-jdk21
---

## glibc-x64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-21 11:29:06 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 22 |
| CPU Cores (end) | 17 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 119 |
| Sample Rate | 1.98/sec |
| Health Score | 124% |
| Threads | 8 |
| Allocations | 79 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 35 |
| Sample Rate | 0.58/sec |
| Health Score | 36% |
| Threads | 8 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (3 unique values: 17-22 cores)</summary>

```
1797870245 22
1797870250 22
1797870255 22
1797870260 22
1797870265 22
1797870270 22
1797870275 22
1797870280 22
1797870285 22
1797870290 22
1797870295 22
1797870300 22
1797870305 22
1797870310 22
1797870315 19
1797870320 19
1797870325 19
1797870330 19
1797870335 19
1797870340 19
```
</details>

---

