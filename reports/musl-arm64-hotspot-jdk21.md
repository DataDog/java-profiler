---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-15 11:17:42 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 41 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 92 |
| Sample Rate | 1.53/sec |
| Health Score | 96% |
| Threads | 8 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 12 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (7 unique values: 29-49 cores)</summary>

```
1797351015 41
1797351020 41
1797351025 31
1797351030 31
1797351035 49
1797351040 49
1797351045 49
1797351050 29
1797351055 29
1797351060 34
1797351065 34
1797351071 34
1797351076 34
1797351081 34
1797351086 34
1797351091 34
1797351096 34
1797351101 39
1797351106 39
1797351111 44
```
</details>

---

