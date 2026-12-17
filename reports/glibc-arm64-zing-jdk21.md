---
layout: default
title: glibc-arm64-zing-jdk21
---

## glibc-arm64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-17 12:58:09 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | zing |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 32 |
| CPU Cores (end) | 31 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 139 |
| Sample Rate | 2.32/sec |
| Health Score | 145% |
| Threads | 8 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 7 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (3 unique values: 31-36 cores)</summary>

```
1797529955 32
1797529960 32
1797529965 32
1797529970 32
1797529975 32
1797529980 32
1797529985 32
1797529990 32
1797529995 36
1797530000 36
1797530005 36
1797530010 36
1797530015 36
1797530020 36
1797530025 36
1797530030 36
1797530035 31
1797530040 31
1797530045 31
1797530050 31
```
</details>

---

