---
layout: default
title: glibc-x64-zing-jdk21
---

## glibc-x64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-18 03:59:05 EST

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
| CPU Cores (start) | 46 |
| CPU Cores (end) | 76 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 111 |
| Sample Rate | 1.85/sec |
| Health Score | 116% |
| Threads | 8 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 6 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (3 unique values: 46-76 cores)</summary>

```
1797584082 46
1797584087 46
1797584092 46
1797584097 46
1797584102 46
1797584107 46
1797584112 48
1797584117 48
1797584122 48
1797584127 48
1797584132 48
1797584137 48
1797584142 48
1797584147 48
1797584152 48
1797584157 76
1797584162 76
1797584167 76
1797584172 76
1797584177 76
```
</details>

---

