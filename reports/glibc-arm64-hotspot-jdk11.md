---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 09:11:55 EST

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
| CPU Cores (start) | 44 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 92 |
| Sample Rate | 1.53/sec |
| Health Score | 96% |
| Threads | 9 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 7 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (3 unique values: 44-64 cores)</summary>

```
1796998090 44
1796998095 44
1796998100 46
1796998105 46
1796998110 46
1796998115 46
1796998120 46
1796998125 46
1796998130 46
1796998135 46
1796998140 64
1796998145 64
1796998150 64
1796998155 64
1796998160 64
1796998165 64
1796998170 64
1796998175 64
1796998181 64
1796998186 64
```
</details>

---

