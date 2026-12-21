---
layout: default
title: glibc-x64-openj9-jdk25
---

## glibc-x64-openj9-jdk25 - ❌ FAIL

**Date:** 2026-12-21 00:06:28 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 96 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 229 |
| Sample Rate | 3.82/sec |
| Health Score | 239% |
| Threads | 7 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ❌
| Metric | Value |
|--------|-------|
| Status | FAIL |
| CPU Samples | 41 |
| Sample Rate | 0.68/sec |
| Health Score | 42% |
| Threads | 2 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (1 unique values: 96-96 cores)</summary>

```
1797829318 96
1797829323 96
1797829328 96
1797829333 96
1797829338 96
1797829343 96
1797829348 96
1797829353 96
1797829358 96
1797829363 96
1797829368 96
1797829373 96
1797829378 96
1797829383 96
1797829388 96
1797829393 96
1797829398 96
1797829403 96
1797829408 96
1797829413 96
```
</details>

---

