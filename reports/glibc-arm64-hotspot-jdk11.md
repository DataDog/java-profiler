---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 10:27:31 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 25 |
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 99 |
| Sample Rate | 1.65/sec |
| Health Score | 103% |
| Threads | 7 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 6 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (1 unique values: 25-25 cores)</summary>

```
1797520878 25
1797520883 25
1797520888 25
1797520893 25
1797520898 25
1797520903 25
1797520908 25
1797520913 25
1797520918 25
1797520923 25
1797520928 25
1797520933 25
1797520938 25
1797520943 25
1797520948 25
1797520953 25
1797520958 25
1797520963 25
1797520968 25
1797520973 25
```
</details>

---

